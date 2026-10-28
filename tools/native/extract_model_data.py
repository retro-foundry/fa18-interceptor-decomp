#!/usr/bin/env python3
"""One-off extractor: the type of the model data region as a packed structure of typed segments.

    extract_model_data.py IMAGE.bin RELOCS.txt OUTPUT.h

The models ($C34A50-$C3D0A0) are streams of 16-bit words with three exceptions the code reads differently:
address cells (32-bit pointers to other model data or tables) and the four byte fields of each model's
ModelBound record (shift nibbles, flags, hull and visible counts). This writes `ModelData`: the region as
consecutive members of type int16_t[], uint8_t * and uint8_t[4], so every value has its real type and
the compiler stores each in the target's byte order. Offsets inside the blocks are unchanged.
"""
import sys

image = open(sys.argv[1], 'rb').read()
relocs = {int(x) for x in open(sys.argv[2]).read().split()}
BASE = 0xC00000
# the model regions: (suffix, first, end); the first is the main one, the others lie in code and variable gaps
REGIONS = [('', 0x34A50, 0x3D0A0), ('8', 0x8718, 0x89F0), ('B', 0xDB50, 0xDDAE), ('C', 0x44500, 0x45624)]


def sw(o): return int.from_bytes(image[o:o + 2], 'big', signed=True)
def lw(o): return int.from_bytes(image[o:o + 4], 'big')


# the models' ModelBound byte fields: bytes 6-9 of the record the header word leads to
import os
single = set()
_p = os.path.join(os.path.dirname(os.path.abspath(__file__)), 'model_bytes.txt')
if os.path.exists(_p):
    single = {int(x, 16) for x in open(_p).read().split() if not x.startswith('#') and all(c in '0123456789abcdefABCDEF' for c in x)}
single = single | {o ^ 1 for o in single}   # whole words
bytes_at = set()
for i in range(219):
    d = lw(0x22048 + i * 20 + 4) - BASE
    if lw(0x22048 + i * 20) in (0xC096BC, 0xC096CA):   # the ground descriptors carry no ModelBound
        continue
    if not any(f <= d < e for _, f, e in REGIONS):
        continue
    at = sw(d)
    if at >= 0:
        at = sw(d + (2 if at & 0x4000 else 4))
    if at == -1:
        continue
    bound = d + (at & 0xFFF)
    bytes_at.add(bound + 6)
    # every bound the level-of-detail list at the descriptor's stream can lead to (draw_model's loop)
    def u16(o): return int.from_bytes(image[o:o + 2], 'big')
    def candidate(code):
        b = d + (code & 0xFFF) + 6
        if any(f <= b < e for _, f, e in REGIONS):
            bytes_at.add(b)
    pos, seen = lw(0x22048 + i * 20 + 8) - BASE, set()
    while any(f <= pos < e for _, f, e in REGIONS) and pos not in seen:
        seen.add(pos)
        w = u16(pos)
        if w & 0x8000:
            candidate(w); break
        if w & 0x4000:
            candidate(u16(pos + 2)); pos += 6; continue
        candidate(u16(pos + 4))
        off = sw(pos + 2)
        if off < 0: break
        pos = d + off

out = open(sys.argv[3], 'w')
out.write('/* The model data, extracted by tools/native/extract_model_data.py: words, address cells and ModelBound bytes. */\n')
out.write('#ifndef FA18_GAME_MODEL_DATA_H\n#define FA18_GAME_MODEL_DATA_H\n#include <stdint.h>\n#include "render/render_layouts.h"\n\nGAME_PACK_BEGIN\n')
for suffix, FIRST, END in REGIONS:
    segments = []   # (offset, kind, size)
    o = FIRST
    while o < END:
        if o in relocs:
            segments.append((o, 'p', 4)); o += 4
        elif o in bytes_at:
            segments.append((o, 'b', 4)); o += 4
        elif o in single:
            n = 1
            while o + n in single and o + n < END and (o + n) not in relocs: n += 1
            segments.append((o, 'b', n)); o += n
        else:
            if segments and segments[-1][1] == 'w':
                segments[-1] = (segments[-1][0], 'w', segments[-1][2] + 2)
            else:
                segments.append((o, 'w', 2))
            o += 2
    # a bound record is 16 bytes: three words before its four byte fields, three words after
    merged, k = [], 0
    while k < len(segments):
        off, kind, size = segments[k]
        if kind == 'b' and size == 4 and merged and merged[-1][1] == 'w' and merged[-1][0] + merged[-1][2] == off and merged[-1][2] >= 6 \
                and k + 1 < len(segments) and segments[k + 1][1] == 'w' and segments[k + 1][0] == off + 4 and segments[k + 1][2] >= 6:
            last = merged.pop()
            if last[2] > 6:
                merged.append((last[0], 'w', last[2] - 6))
            merged.append((off - 6, 'B', 16))
            nxt = segments[k + 1]
            if nxt[2] > 6:
                merged.append((nxt[0] + 6, 'w', nxt[2] - 6))
            k += 2
            continue
        merged.append(segments[k]); k += 1
    segments = merged
    out.write('typedef struct GAME_PACKED ModelData%s {\n' % suffix)
    for off, kind, size in segments:
        name = '%s_%05X' % (kind, BASE + off)
        if kind == 'w':
            out.write('    int16_t %s[%d];\n' % (name, size // 2))
        elif kind == 'p':
            out.write('    uint8_t *%s;\n' % name)
        elif kind == 'B':
            out.write('    ModelBound bound_%05X;\n' % (BASE + off))
        else:
            out.write('    uint8_t %s[%d];\n' % (name, size))
    out.write('} ModelData%s;\n\n' % suffix)
    print('ModelData%s:' % suffix, len(segments), 'segments;', sum(1 for s in segments if s[1] == 'p'), 'address cells;', sum(1 for s in segments if s[1] == 'B'), 'bound records')
out.write('/* The first byte of the main model data region, and a game address within it. */\n')
out.write('#define MODEL_DATA_BASE 0x%06XU\n' % (BASE + REGIONS[0][1]))
out.write('#define MODEL_AT(address) ((uint8_t *)&native_game_image.model_data + ((address) - MODEL_DATA_BASE))\n')
out.write('GAME_PACK_END\n#endif\n')
