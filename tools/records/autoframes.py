#!/usr/bin/env python3
"""autoframes.py scan.tsv RDDIR : a struct per (file, function, frame base)"""
import json, os, re, sys, collections
rows = [l.rstrip('\n').split('\t') for l in open(sys.argv[1])]
out = sys.argv[2]
def camel(s):
    return ''.join(p[:1].upper() + p[1:] for p in re.split(r'_+', s) if p)
types, rules, used = {}, [], set()
heads = {}
for rel, fn, base, n, offs in rows:
    last = re.split(r'\.|->', base)[-1]
    if last != 'frame' or fn in ('None', ''):
        continue
    d = os.path.dirname(rel)
    stem = os.path.basename(rel)[:-2]
    name = camel(fn) + 'Frame'
    if name in used:
        name = camel(stem) + name
    n2 = 1
    while name in used:
        n2 += 1
        name = f"{camel(stem)}{camel(fn)}Frame{n2}"
    used.add(name)
    h = f"{d}/frame_layouts.h"
    heads[h] = f"Stack-frame layouts of the original routines in {d}/: arguments above the frame pointer, locals below it."
    types[name] = {"header": h, "doc": f"The stack frame {fn} works in ({rel}): arguments above the frame base, locals below it."}
    rules.append((rel, fn, base, name))
t = {"_headers": heads}
t.update(types)
json.dump(t, open(os.path.join(out, 'types_frames.json'), 'w'), indent=1)
by = collections.OrderedDict()
for rel, fn, base, name in rules:
    by.setdefault(rel, []).append((fn, base, name))
with open(os.path.join(out, 'frames.rules'), 'w') as f:
    for rel, items in by.items():
        f.write(f"@file {rel}\n")
        for fn, base, name in items:
            f.write(f"{fn}:{base} = {name}\n")
        f.write("\n")
print(len(types), "frame types in", len(heads), "headers")
