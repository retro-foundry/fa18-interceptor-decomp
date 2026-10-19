#!/usr/bin/env python3
"""Turn GAME_REF(T, CONSTANT)->field on a fixed-address object into a named
member of native_game_image.

    objects.py DIR

For each (T, CONSTANT) pair used with a CONSTANT defined in globals.h inside the
image window, game_image.h gets `GAME_OBJECT(constant_lowercase, T, CONSTANT);`
(suffixed with the type when a constant is used with two types) and the use
becomes `native_game_image.constant_lowercase.value.field`."""
import collections
import pathlib
import re
import sys

SKIP = {'MESSAGE_FLAGS'}


def main(root):
    defs = {m[1]: int(m[2], 16) for m in re.finditer(
        r'^#define\s+(\w+)\s+(0x[0-9A-Fa-f]+)u?\b', pathlib.Path(root, 'game/globals.h').read_text(), re.M)}
    pairs = collections.OrderedDict()
    files = sorted(p for p in pathlib.Path(root).rglob('*') if p.suffix in ('.c', '.h'))
    local = {}
    for p in files:
        if p.name != 'globals.h':
            for m in re.finditer(r'^#define\s+(\w+)\s', p.read_text(), re.M):
                local.setdefault(m[1], set()).add(p)
    pat = re.compile(r'GAME_REF\((\w+), ([A-Z][A-Z0-9_]*)\)->')
    for p in files:
        for m in pat.finditer(p.read_text()):
            T, c = m[1], m[2]
            if c in defs and c not in SKIP and 0xC00000 <= defs[c] < 0xC80000 and p not in local.get(c, ()):
                pairs.setdefault((T, c), 0)
    types = collections.defaultdict(set)
    for T, c in pairs:
        types[c].add(T)
    name = {(T, c): c.lower() + ('' if len(types[c]) == 1 else '_' + T.lower()) for T, c in pairs}
    for p in files:
        t = p.read_text()
        n = pat.sub(lambda m: f'native_game_image.{name[(m[1], m[2])]}.value.' if (m[1], m[2]) in name and p not in local.get(m[2], ()) else m[0], t)
        if n != t:
            if p.suffix == '.c' and '"game/game_image.h"' not in n:
                lines = n.split('\n')
                first = min(i for i, l in enumerate(lines) if l.startswith('#include'))
                lines.insert(first + 1, '#include "game/game_image.h"')
                n = '\n'.join(lines)
            p.write_text(n)
    img = pathlib.Path(root, 'game/game_image.h')
    t = img.read_text()
    if 'GAME_OBJECT' not in t:
        t = t.replace('union GameImage {', '''/* An object of type T at a fixed game address, overlaid on the image. */
#define GAME_OBJECT(name, T, address) \\
    struct { uint8_t before[(address) - 0xC00000u]; T value; } name

union GameImage {''', 1)
    members = ''.join(f'    GAME_OBJECT({n}, {T}, {c});\n' for (T, c), n in name.items()
                      if f'GAME_OBJECT({n},' not in t)
    t = t.replace('''        ControlRecord control[16];
    } records;
''', '''        ControlRecord control[16];
    } records;
''' + members, 1)
    img.write_text(t)
    print(len(name), 'objects')


if __name__ == '__main__':
    main(sys.argv[1])
