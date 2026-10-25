#!/usr/bin/env python3
"""Make the nested union/struct scaffolding of a record type anonymous, and flatten every use.

    flatten_members.py TYPE HEADER      (from projects/fa18-interceptor/native)

The scaffolding names (u00, s00, u0A, ...) only kept the 68000 field order on both byte orders. This removes the
declarators from `typedef struct GAME_PACKED TYPE {...}`, points each GAME_FIELD_AT(TYPE, name, path, off) at its
last path segment, and rewrites each use the compilers report ("no member named 'u00' in TYPE"), at the position they
give, from the type's own path table. It builds the host (clang) and the RTG-040 gcc objects until neither complains.
Check afterwards with tools/native/asm_snapshot.sh.
"""
import os, re, subprocess, sys

typ, header = sys.argv[1], sys.argv[2]
s = open(header).read()
m = re.search(r'typedef struct GAME_PACKED %s \{' % typ, s)
i, depth = m.end(), 1
while depth:
    depth += {'{': 1, '}': -1}.get(s[i], 0); i += 1
body = s[m.end():i]
body2 = re.sub(r'\}\s*(?:u|s)[0-9A-Fa-f]{2,4};', '};', body)
s = s[:m.end()] + body2 + s[i:]
paths = {}
def field(g):
    path = g[3]
    last = path.split('.')[-1]
    if path != last: paths[path] = last
    return 'GAME_FIELD_AT(%s, %s, %s, %s);' % (typ, g[2], last, g[4])
s = re.sub(r'GAME_FIELD_AT\((%s), (\w+), ([\w.]+), (0x[0-9A-Fa-f]+)\);' % typ, field, s)
open(header, 'w').write(s)
print(len(paths), 'paths to flatten')
ordered = sorted(paths.items(), key=lambda t: -len(t[0]))

host = 'cmake --build build/linux32-lockstep-clang --target fa18_native --parallel 1 -- -k 2>&1'
rtg = 'nix develop .#local --command sh scripts/build_amiga_gcc.sh >/dev/null 2>&1; cat build/amiga-gcc-obj/errors.log'
pats = [re.compile(r"^(/[^:]+|src/[^:]+):(\d+):(\d+): error: no member named '(\w+)' in '(?:struct )?%s'" % typ, re.M),
        re.compile(r"^(/[^:]+|src/[^:]+):(\d+):(\d+): error: '(?:struct )?%s' has no member named '(\w+)'" % typ, re.M)]
def fix(output):
    locs = {}
    for p in pats:
        for g in p.finditer(output): locs.setdefault(g[1], set()).add((int(g[2]), int(g[3])))
    n = 0
    for f, ls in locs.items():
        f = os.path.relpath(f)
        lines = open(f).read().split('\n')
        for l, c in sorted(ls, reverse=True):
            seg = lines[l - 1][c - 1:]
            for path, name in ordered:
                at = seg.find(path, 0, 4) if seg[:1] in '.>' else (0 if seg.startswith(path) else -1)   # gcc may point at the '.'
                if at >= 0 and not re.match(r'\w', seg[at + len(path):at + len(path) + 1] or ' '):
                    k = c - 1 + at
                    lines[l - 1] = lines[l - 1][:k] + name + lines[l - 1][k + len(path):]; n += 1; break
            else:
                print('unmatched', f, l, seg[:70])
        open(f, 'w').write('\n'.join(lines))
    return n
for cmd in (host, rtg):
    for _ in range(12):
        out = subprocess.run(cmd, shell=True, text=True, capture_output=True).stdout
        n = fix(out)
        print(('host' if cmd is host else 'rtg'), 'fixed', n)
        if not n: break
