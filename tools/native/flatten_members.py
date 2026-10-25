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
err_typ = sys.argv[3] if len(sys.argv) > 3 else typ   # the name the compilers print for an access (GameData is reached through GameImage)
s = open(header).read()
m = re.search(r'typedef struct GAME_PACKED %s \{' % typ, s)
i, depth = m.end(), 1
while depth:
    depth += {'{': 1, '}': -1}.get(s[i], 0); i += 1
body = s[m.end():i]

def member_name(decl):
    decl = decl.strip()
    h = re.match(r'GAME_HIGH_WORD\(\s*[\w ]+,\s*(\w+)\)', decl)
    if h: return [h[1] + '_low', h[1]]
    d = re.sub(r'\[[^\]]*\]', '', decl)
    d = re.sub(r':\s*\d+$', '', d).strip()
    m = re.search(r'(\w+)\s*$', d)
    return [m[1]] if m else []

def analyse(body):
    """Blocks of a typedef body: [start, end, declarator, parent index, member names declared directly]."""
    blocks = [[0, len(body), '', -1, set()]]
    stack = [0]
    i, cur = 0, ''
    while i < len(body):
        c = body[i]
        if c == '#':
            j = body.find('\n', i); i = j if j >= 0 else len(body); continue
        if c == '/' and body[i:i + 2] == '/*':
            i = body.index('*/', i) + 2; continue
        if c == '{':
            blocks.append([i, None, '', stack[-1], set()]); stack.append(len(blocks) - 1); cur = ''
        elif c == '}':
            b = stack.pop(); blocks[b][1] = i
            j = body.index(';', i); decl = body[i + 1:j].strip()
            blocks[b][2] = decl
            if decl and not re.match(r'(?:u|s)[0-9A-Fa-f]{2,4}$', decl) :   # a named member of a real name
                blocks[stack[-1]][4].update(member_name('x ' + decl))
            i = j; cur = ''
        elif c == ';':
            if cur.strip(): blocks[stack[-1]][4].update(member_name(cur))
            cur = ''
        else:
            cur += c
        i += 1
    return blocks

core = body[:-1]   # without the typedef's closing brace
blocks = analyse(core)
scaffold = {k for k, b in enumerate(blocks) if re.match(r'(?:u|s)[0-9A-Fa-f]{2,4}$', b[2])}
def chain(k):
    while k >= 0:
        yield k; k = blocks[k][3]
import collections
names = collections.Counter(blocks[k][2] for k in scaffold)
keep = {k for k in scaffold if names[blocks[k][2]] > 1}   # one name for two levels: leave both, uses cannot tell them apart by name
while True:
    # the flat namespace: each member name with the blocks (as owners) that declare it, a kept block being its own scope
    declared = {}   # (scope, name) -> the blocks that declare it in that scope
    for k, b in enumerate(blocks):
        scope = next((a for a in chain(k) if a in keep), -1)
        for n in b[4]:
            declared.setdefault((scope, n), set()).add(k)
    clash = {n for (sc, n), ks in declared.items() if len(ks) > 1}
    changed = False
    for n in clash:
        for k, b in enumerate(blocks):
            if n in b[4] and len(declared.get((next((a for a in chain(k) if a in keep), -1), n), ())) > 1:
                for a in chain(k):
                    if a in scaffold and a not in keep:
                        keep.add(a); changed = True; break
    if not changed: break
# members that are still declared twice in the same flat scope (two owners that are both the top) are real duplicates
flat_blocks = scaffold - keep
print(len(scaffold), 'scaffolding blocks;', len(keep), 'kept named (name clashes)')
if os.environ.get('DRY'): sys.exit(0)
out, last = [], 0
for k in sorted(flat_blocks, key=lambda k: blocks[k][1]):
    b = blocks[k]
    j = core.index(';', b[1])
    out.append(core[last:b[1] + 1] + ';'); last = j + 1
out.append(core[last:])
body2 = ''.join(out) + '}'
removed = {blocks[k][2] for k in flat_blocks}
s = s[:m.end()] + body2 + s[i:]
paths = {}
def field(g):
    path = g[3]
    segs = path.split('.')
    last = '.'.join(x for x in segs if x not in removed)
    if path != last: paths[path] = last
    return 'GAME_FIELD_AT(%s, %s, %s, %s);' % (typ, g[2], last, g[4])
s = re.sub(r'GAME_FIELD_AT\((%s), (\w+), ([\w.]+), (0x[0-9A-Fa-f]+)\);' % typ, field, s)
open(header, 'w').write(s)
print(len(paths), 'paths to flatten')
ordered = sorted(paths.items(), key=lambda t: -len(t[0]))

host = 'cmake --build build/linux32-lockstep-clang --target fa18_native --parallel 1 -- -k 2>&1'
rtg = 'nix develop .#local --command sh scripts/build_amiga_gcc.sh >/dev/null 2>&1; cat build/amiga-gcc-obj/errors.log'
pats = [re.compile(r"^(/[^:]+|src/[^:]+):(\d+):(\d+): error: no member named '(\w+)' in '(?:struct |union )?%s(?:::[^']*)?'" % err_typ, re.M),
        re.compile(r"^(/[^:]+|src/[^:]+):(\d+):(\d+): error: '(?:struct |union )?%s(?:::[^']*)?' has no member named '(\w+)'" % err_typ, re.M)]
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
                g = re.match(r'(?:\.|>)?((?:u|s)[0-9A-Fa-f]{2,4})\.', seg)   # a scaffolding name the field table has no path for
                if g and g[1] in removed:
                    k = c - 1 + seg.index(g[1])
                    lines[l - 1] = lines[l - 1][:k] + lines[l - 1][k + len(g[1]) + 1:]; n += 1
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
