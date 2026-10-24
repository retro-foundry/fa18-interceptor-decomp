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
FIRST, END = 0x34A50, 0x3D0A0


def sw(o): return int.from_bytes(image[o:o + 2], 'big', signed=True)
def lw(o): return int.from_bytes(image[o:o + 4], 'big')


# the models' ModelBound byte fields: bytes 6-9 of the record the header word leads to
bytes_at = set()
for i in range(219):
    d = lw(0x22048 + i * 20 + 4) - BASE
    if not (FIRST <= d < END):
        continue
    at = sw(d)
    if at >= 0:
        at = sw(d + (2 if at & 0x4000 else 4))
    if at == -1:
        continue
    bound = d + (at & 0xFFF)
    bytes_at.add(bound + 6)

segments = []   # (offset, kind, size)
o = FIRST
while o < END:
    if o in relocs:
        segments.append((o, 'p', 4)); o += 4
    elif o in bytes_at:
        segments.append((o, 'b', 4)); o += 4
    else:
        if segments and segments[-1][1] == 'w':
            segments[-1] = (segments[-1][0], 'w', segments[-1][2] + 2)
        else:
            segments.append((o, 'w', 2))
        o += 2

with open(sys.argv[3], 'w') as f:
    f.write('/* The model data, extracted by tools/native/extract_model_data.py: words, address cells and ModelBound bytes. */\n')
    f.write('#ifndef FA18_GAME_MODEL_DATA_H\n#define FA18_GAME_MODEL_DATA_H\n#include <stdint.h>\n\n')
    f.write('typedef struct __attribute__((packed)) ModelData {\n')
    for off, kind, size in segments:
        name = '%s_%05X' % (kind, BASE + off)
        if kind == 'w':
            f.write('    int16_t %s[%d];\n' % (name, size // 2))
        elif kind == 'p':
            f.write('    uint8_t *%s;\n' % name)
        else:
            f.write('    uint8_t %s[4];\n' % name)
    f.write('} ModelData;\n\n')
    f.write('/* The first byte of the model data region, and a game address within it. */\n')
    f.write('#define MODEL_DATA_BASE 0x%06XU\n' % (BASE + FIRST))
    f.write('#define MODEL_AT(address) ((uint8_t *)&native_game_image.model_data + ((address) - MODEL_DATA_BASE))\n')
    f.write('#endif\n')
print(len(segments), 'segments;', sum(1 for s in segments if s[1] == 'p'), 'address cells;', sum(1 for s in segments if s[1] == 'b'), 'bound byte groups')
