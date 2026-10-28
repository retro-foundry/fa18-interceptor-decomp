#!/usr/bin/env python3
"""One-off extractor: the terrain template cell tables as typed C data.

    extract_template_cells.py IMAGE.bin OUTPUT.c

IMAGE.bin is the 512 KB window ($C00000-$C7FFFF) as the game starts. The original keeps three
directories of 128 word offsets at $C42290/$C42390/$C42490; each offset reaches a block (a byte count,
the sorted cell keys, then one address per key) and each address a byte stream of entries
(header, flags and, unless flags bit 7 is set, an x and a z word) ended by $FF.  This writes the same
information as arrays of structures (world/template_cells.h): no offsets, no addresses, no byte order.
The result is game data and is committed as source on the user's instruction.
"""
import sys

image = open(sys.argv[1], 'rb').read()
BASE = 0xC00000
DIRS = (0x42290, 0x42390, 0x42490)


def sw(o): return int.from_bytes(image[o:o + 2], 'big', signed=True)
def uw(o): return int.from_bytes(image[o:o + 2], 'big')
def lw(o): return int.from_bytes(image[o:o + 4], 'big')


streams = {}   # image offset -> name
sets = {}
out_streams = []
out_sets = []


def stream_name(offset):
    if offset in streams:
        return streams[offset]
    name = 'template_stream_%05X' % (BASE + offset)
    streams[offset] = name
    entries = []
    o = offset
    while True:
        header = image[o]
        if header == 0xFF:
            entries.append('{0xFF, 0, 0, 0}')
            break
        flags = image[o + 1]
        o += 2
        if flags & 0x80:
            entries.append('{0x%02X, 0x%02X, 0, 0}' % (header, flags))
        else:
            entries.append('{0x%02X, 0x%02X, %d, %d}' % (header, flags, uw(o), uw(o + 2)))
            o += 4
    out_streams.append('static const TemplateEntry %s[] = {\n    %s\n};' % (name, ',\n    '.join(entries)))
    return name


def set_name(offset):
    if offset in sets:
        return sets[offset]
    name = 'template_set_%05X' % (BASE + offset)
    sets[offset] = name
    nbytes = sw(offset)
    if nbytes < 0:
        out_sets.append('static const TemplateCellSet %s = {%d, 0, 0};' % (name, nbytes))
        return name
    count = nbytes // 2
    keys = [sw(offset + 2 + 2 * i) for i in range(count)]
    entries = offset + nbytes + 2
    pointers = [stream_name(lw(entries + 4 * i) - BASE) for i in range(count)]
    # The original's binary search also probes one key past the list: the high word of the first address.
    keys.append(uw(entries))
    out_sets.append('static const int16_t %s_keys[] = {%s};\n'
                    'static const TemplateEntry *const %s_streams[] = {%s};\n'
                    'static const TemplateCellSet %s = {%d, %s_keys, %s_streams};'
                    % (name, ', '.join(str(k) for k in keys), name, ', '.join(pointers), name, count, name, name))
    return name


directory = []
for base in DIRS:
    row = []
    for r in range(128):
        rel = sw(base + 2 * r)
        row.append(set_name(base + rel) if rel > 0 else '0')
    directory.append(row)

with open(sys.argv[2], 'w') as f:
    f.write('/* The terrain template cell tables, extracted by tools/native/extract_template_cells.py. */\n')
    f.write('#include "world/template_cells.h"\n\n')
    f.write('\n'.join(out_streams) + '\n\n')
    f.write('\n\n'.join(out_sets) + '\n\n')
    f.write('const TemplateCellSet *const template_directory[3][128] = {\n')
    for row in directory:
        f.write('    {' + ', '.join(('&' + n) if n != '0' else '0' for n in row) + '},\n')
    f.write('};\n')
print(len(streams), 'streams', len(sets), 'sets')
