#!/usr/bin/env python3
"""Grow fixed-table arrays in game_vars.h to the length the code indexes them to.

    grow_arrays.py SRC  struct.member=length ...

The elements after the current end are taken from the members that follow it
(contiguous, same width: their uses become `array[k]`, cast back to their old
type when it differs in signedness) and from the unnamed bytes after them."""
import pathlib
import re
import sys

sys.path.insert(0, str(pathlib.Path(__file__).parent))
from tables import parse_vars, IMAGE_PAGE  # noqa: E402

CT = {'uint8_t': 1, 'int8_t': 1, 'uint16_t': 2, 'int16_t': 2, 'uint32_t': 4, 'int32_t': 4}


def main(root, requests):
    vars_path = pathlib.Path(root, 'game/game_vars.h')
    text = vars_path.read_text()
    structs = parse_vars(text)
    absorbed = []          # (struct, member, array, k, old ctype)
    for req in requests:
        key, want = req.split('=')
        vt, name = key.split('.')
        want = int(want)
        lines = structs[vt]
        idx = next(i for i, l in enumerate(lines) if re.match(rf'    \w+ {name}\[\d+\];', l))
        m = re.match(rf'    (\w+) {name}\[(\d+)\]; /\* \+([0-9A-F]+)(.*)', lines[idx])
        ctype, have, offset = m[1], int(m[2]), int(m[3], 16)
        width = CT[ctype]
        if want <= have:
            continue
        end = offset + width * have
        need = (want - have) * width
        edited = list(lines)
        i, k = idx + 1, have
        while need > 0:
            l = lines[i]
            mm = re.match(r'    (u?int(?:8|16|32)_t) (\w+); /\* \+([0-9A-F]+)', l)
            un = re.match(r'    uint8_t unknown_([0-9A-F]+)\[(\d+)\];', l)
            if mm and int(mm[3], 16) == end and CT[mm[1]] == width:
                absorbed.append((vt, mm[2], name, k, mm[1], ctype))
                edited[i] = None
                end += width; need -= width; k += 1
            elif un and int(un[1], 16) == end:
                size = int(un[2])
                take = min(size - size % width if size % width else size, need)
                take -= take % width
                if take == 0:
                    raise SystemExit(f'{vt}.{name}: no room')
                left = size - take
                edited[i] = f'    uint8_t unknown_{end + take:X}[{left}];' if left else None
                end += take; need -= take; k += take // width
            else:
                raise SystemExit(f'{vt}.{name}: cannot grow past {l.strip()}')
            i += 1
        edited[idx] = re.sub(rf'{name}\[\d+\]', f'{name}[{want}]', edited[idx], count=1)
        new = '\n'.join(l for l in edited if l is not None)
        text = text.replace('\n'.join(lines), new, 1)
        structs[vt] = new.split('\n')
    for vt, name, *_ in absorbed:
        text = re.sub(rf'^GAME_FIELD_AT\({vt}, {name}, {name}, 0x[0-9A-F]+\);\n', '', text, flags=re.M)
    vars_path.write_text(text)
    for p in sorted(pathlib.Path(root).rglob('*')):
        if p.suffix not in ('.c', '.h') or p == vars_path:
            continue
        t = p.read_text()
        o = t
        for vt, name, arr, k, old, new in absorbed:
            cast = '' if old == new else f'({old})'
            pre, post = ('(', ')') if cast else ('', '')
            if IMAGE_PAGE.match(vt):
                pat = rf'native_game_image\.page\.c{IMAGE_PAGE.match(vt)[1]}\.vars\.{name}\b(?!\s*\[)'
                rep = f'{pre}{cast}native_game_image.page.c{IMAGE_PAGE.match(vt)[1]}.vars.{arr}[{k}]{post}'
            else:
                pat = rf'GAME_REF\({vt}, {vt}_base\)->{name}\b(?!\s*\[)'
                rep = f'{pre}{cast}GAME_REF({vt}, {vt}_base)->{arr}[{k}]{post}'
            t = re.sub(pat, lambda m: rep, t)
            t = t.replace(f'GAME_ADDR({vt}, {vt}_base, {name})', f'GAME_ADDR({vt}, {vt}_base, {arr}[{k}])')
        if t != o:
            p.write_text(t)
    print(len(absorbed), 'members merged into arrays')


if __name__ == '__main__':
    main(sys.argv[1], sys.argv[2:])
