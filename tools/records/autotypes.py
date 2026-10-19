#!/usr/bin/env python3
"""autotypes.py scanall.tsv RDDIR : placeholder shape types for the remaining pointer roles.

A role is (file, last token of the base expression); short or generic names
(a, b, p, ...) are scoped to their function. The role's type is a *shape*: the
set of (offset, width) fields the code uses, named by that shape (Shape_w0_w2 =
words at +0 and +2). Roles with the same shape share one type."""
import hashlib, json, os, re, sys, collections
rows = [l.rstrip('\n').split('\t') for l in open(sys.argv[1])]
out = sys.argv[2]
tag = sys.argv[3] if len(sys.argv) > 3 else ''
GENERIC = {'a', 'b', 'c', 'p', 'q', 'v', 's', 'r', 'in', 'at', 'out', 'to', 'from', 'next', 'entry', 'address',
           'cursor', 'data', 'source', 'destination', 'input', 'output', 'table', 'stream', 'list', 'item'}
TOK = re.compile(r'^(-?[0-9a-f]+)([us])(8|16|32)([rw])$')
def role_name(base):
    m = re.match(r'^([A-Za-z_]\w*)\s*\(', base)
    if m:
        return m.group(1)                       # a call: named for the routine
    if base.startswith('*'):
        return 'deref_' + re.split(r'\.|->', base[1:].strip())[-1]
    return re.split(r'\.|->', re.sub(r'(\+\+|--)$', '', base))[-1]


roles = collections.OrderedDict()   # (rel, scope, last) -> {'members': set, 'fields': set}
for rel, fn, base, n, offs in rows:
    if fn in ('None', ''):
        continue
    last = role_name(base)
    scope = fn if (len(last) <= 2 or last in GENERIC) else None
    r = roles.setdefault((rel, scope, last), {'members': set(), 'fields': set()})
    r['members'].add((fn, base))
    for t in offs.split():
        m = TOK.match(t)
        r['fields'].add((int(m.group(1), 16), int(m.group(3)) // 8))
def fname(off, w):
    return f"{'bwxl'[{1:0,2:1,4:3}[w]]}{'n' if off < 0 else ''}{abs(off):X}"
def shape_name(fields):
    parts = [fname(o, w) for o, w in sorted(fields)]
    if len(parts) <= 6:
        return 'Shape_' + '_'.join(parts)
    h = hashlib.sha1(','.join(parts).encode()).hexdigest()[:6]
    return f"Shape_{'_'.join(parts[:3])}_and_{len(parts)-3}_more_{h}"
types, rules = {}, collections.OrderedDict()
for (rel, scope, last), r in roles.items():
    name = shape_name(r['fields'])
    if name not in types:
        types[name] = {"header": "game/shapes.h", "names": {f"0x{o:02X}/{w}": fname(o, w) for o, w in r['fields']},
                       "doc": "Placeholder: the offsets and widths the code reads through a pointer; "
                              "fields are named by width (b w l) and offset until the data is understood."}
    for fn, base in sorted(r['members']):
        rules.setdefault(rel, []).append((fn if scope else '', base, name))
t = {"_headers": {"game/shapes.h": "Shapes of data reached through pointers whose records are not yet understood."}}
t.update(types)
json.dump(t, open(os.path.join(out, f'types_auto{tag}.json'), 'w'), indent=1)
with open(os.path.join(out, f'auto_pointers{tag}.rules'), 'w') as f:
    for rel, items in rules.items():
        f.write(f"@file {rel}\n")
        for fn, base, name in dict.fromkeys(items):
            f.write(f"{fn}:{base} = {name}\n")
        f.write("\n")
print(len(types), "shape types;", sum(len(set(v)) for v in rules.values()), "rules;", len(roles), "roles")
