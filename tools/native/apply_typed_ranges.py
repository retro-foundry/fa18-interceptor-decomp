#!/usr/bin/env python3
"""One-off: types the byte regions of GameData that the read trap (src/diagnostics/read_trap.c) saw read or written as words or longs.

    apply_typed_ranges.py TRAP.log PROBE.o GAME_VARS.h

Each `uint8_t name[N];` member of GameData that holds such an access is split into byte pieces and int16_t / int32_t
pieces (the piece at the start keeps the name through an anonymous union with its byte view, so the code that takes the
name's address is unchanged). The structure stays packed, so every address is the original's. The game data
initialiser is then regenerated (tools/native/regen_game_data.sh) with the new types."""
import re, sys
from elftools.elf.elffile import ELFFile

log, probe, header = sys.argv[1:4]
reloc_cells = set(int(x) for x in open(sys.argv[4]).read().split()) if len(sys.argv) > 4 else set()   # address cells stay pointers
# the kinds seen per byte: 1 read word, 2 read long, 4 write word, 8 write long
kinds = {}
for line in open(log):
    m = re.match(r'RANGE ([0-9a-f]+) (\d+) kinds=([0-9a-f]+)', line)
    if m:
        a, n, k = int(m.group(1), 16), int(m.group(2)), int(m.group(3), 16)
        for i in range(a, a + n):
            kinds[i] = kinds.get(i, 0) | k

# top-level member offsets of GameData
elf = ELFFile(open(probe, 'rb')); dwarf = elf.get_dwarf_info()
dies = {}
for cu in dwarf.iter_CUs():
    for die in cu.iter_DIEs():
        dies[die.offset] = die
members = {}
for die in dies.values():
    if die.tag == 'DW_TAG_structure_type' and 'DW_AT_name' in die.attributes and die.attributes['DW_AT_name'].value == b'GameData':
        for c in die.iter_children():
            if c.tag == 'DW_TAG_member' and 'DW_AT_name' in c.attributes:
                members[c.attributes['DW_AT_name'].value.decode()] = c.attributes['DW_AT_data_member_location'].value
        break


# the map packet payloads stay the original's big-endian bytes (world/map_packet_*.c parses them)
BYTE_RANGES = [(0x29F00, 0x2B3BD), (0x42CA8, 0x44500)]
reloc_bytes = {c + k for c in reloc_cells for k in range(4)}
def split(base, size):
    """The pieces (kind, start, length) of a byte region: 'b' bytes, 'w' words, 'l' longs. Observed accesses give
    the types; the bytes between them take the type before them (tables are of one kind)."""
    unit = []
    for i in range(size):
        k = kinds.get(base + i, 0)
        if any(a <= base + i < b for a, b in BYTE_RANGES): unit.append('x'); continue
        if (base + i) in reloc_bytes:
            unit.append('p'); continue
        unit.append('l' if (k & 10) and not (k & 5) else 'w' if (k & 15) else 'b' if k else '')
    if not any(u in ('w', 'l') for u in unit):
        return None
    last = next(u for u in unit if u and u not in ('x', 'p'))
    for i in range(size):
        if unit[i] == 'x': unit[i] = 'b'; last = 'b'
        elif unit[i] == 'p': pass
        elif unit[i]: last = unit[i]
        else: unit[i] = last
    # runs of one type; words and longs start on their own boundary; address cells are pointers
    pieces = []
    i = 0
    while i < size:
        if unit[i] == 'p':
            j = i
            while j < size and unit[j] == 'p': j += 1
            start = i
            while start < j and (base + start) not in reloc_cells: start += 1
            if start > i: pieces.append(('b', i, start - i))
            end = start
            while end + 4 <= j and (base + end) in reloc_cells: end += 4
            if end > start: pieces.append(('p', start, end - start))
            if end < j: pieces.append(('b', end, j - end))
            i = j; continue
        j = i
        while j < size and unit[j] == unit[i]: j += 1
        kind = unit[i]
        start, end = i, j
        step = {'w': 2, 'l': 4, 'b': 1}[kind]
        if kind != 'b':
            if (base + start) & 1: start -= 1
            if (end - start) % step: end -= (end - start) % step
        if kind == 'b' or end > start: pieces.append((kind, start, end - start))
        i = j
    fixed = []; at = 0
    for kind, start, length in pieces:
        start = max(start, at)
        end = min(start + length, size)
        if end <= start: continue
        if start > at: fixed.append(('b', at, start - at))
        fixed.append((kind, start, end - start)); at = end
    if at < size: fixed.append(('b', at, size - at))
    return fixed

# byte arrays inside unions, by the union's name and base
UNION_BYTES = {'u97D2': 0x297D2}
text = open(header).read().split('\n')
out = []
changed = 0
for line in text:
    m = re.match(r'^        uint8_t bytes\[(\d+)\];(.*)$', line)
    if m:
        # the union is named on the closing line; find it by looking ahead
        k = len(out)
        j = text.index(line) if False else None
    out.append(line)
text = out
out = []
i = 0
while i < len(text):
    line = text[i]
    m = re.match(r'^    union GAME_PACKED \{$', line)
    handled = False
    if m:
        j = i
        while not text[j].startswith('    } '): j += 1
        close = re.match(r'^    \} (\w+);', text[j])
        if close and close.group(1) in UNION_BYTES:
            base = UNION_BYTES[close.group(1)]
            for k in range(i, j):
                mm = re.match(r'^        uint8_t bytes\[(\d+)\];(.*)$', text[k])
                if mm:
                    final = split(base + 0, int(mm.group(1)))
                    if final:
                        pieces = ['            %s w_%04X[%d];' % ({'w': 'int16_t', 'l': 'uint32_t', 'p': 'uint8_t *'}[kd], st, ln // {'w': 2, 'l': 4, 'p': 4}[kd]) if kd != 'b' else '            uint8_t b_%04X[%d];' % (st, ln) for kd, st, ln in final]
                        out.extend(text[i:k])
                        out.append('        struct GAME_PACKED {')
                        out.extend(pieces)
                        out.append('        } typed;')
                        out.append(text[k])
                        out.extend(text[k + 1:j + 1])
                        i = j + 1; handled = True; changed += 1
                        break
    if handled: continue
    out.append(line); i += 1
text = out
out = []
for line in text:
    m = re.match(r'^    uint8_t (\w+)\[(\d+)\];(.*)$', line)
    if not m or m.group(1) not in members:
        out.append(line); continue
    name, size, tail = m.group(1), int(m.group(2)), m.group(3)
    final = split(members[name], size)
    if not final:
        out.append(line); continue
    first = True
    for kind, start, length in final:
        label = name if first else '%s_%04X' % (name, start)
        if kind == 'b':
            out.append('    uint8_t %s[%d];%s' % (label, length, tail if first else ''))
        else:
            ctype, step = {'w': ('int16_t', 2), 'l': ('uint32_t', 4), 'p': ('uint8_t *', 4)}[kind]
            if first:
                out.append('    union GAME_PACKED { %s %s_%s[%d]; uint8_t %s[%d]; };%s' % (ctype, name, kind, length // step, name, length, tail))
            else:
                out.append('    %s %s[%d];' % (ctype, label, length // step))
        first = False
    changed += 1
open(header, 'w').write('\n'.join(out))
print('split', changed, 'members')
