#!/usr/bin/env python3
"""suggest_control_records.py scan.tsv SRC OUT.rules : bases whose accesses all match known ControlRecord fields"""
import re, sys, collections
rows = [l.rstrip('\n').split('\t') for l in open(sys.argv[1])]
src = sys.argv[2]
# known (offset,width) pairs of ControlRecord, from the generated header
h = open(f"{src}/game/records.h").read()
known = set()
for m in re.finditer(r'#define ControlRecord_at_(\w+)\(b\) \(\(gaddr\)\(b\) \+ 0x([0-9A-F]+)u\)\n#define ControlRecord_get_\1\(b\) rd_([us])(\d+)', h):
    known.add((int(m.group(2), 16), int(m.group(4)) // 8))
HIGH = {0x62, 0x63, 0x5F, 0x6E, 0x6C, 0x56, 0x58, 0x5A, 0x65, 0x7C, 0x4A, 0x4C, 0x3D, 0x2B, 0x20, 0x18, 0x14, 0x1C,
        0x66, 0x68, 0x6A, 0x64, 0x7A, 0x7D, 0x3A, 0x38, 0x39}
tok = re.compile(r'^(-?[0-9a-f]+)([us])(8|16|32)([rw])$')
acc, rej = collections.defaultdict(list), []
for rel, fn, base, n, offs in rows:
    if fn in ('None', ''):
        continue
    pairs = []
    for t in offs.split():
        m = tok.match(t)
        if not m:
            pairs = None; break
        pairs.append((int(m.group(1), 16), int(m.group(3)) // 8))
    # offs may be truncated by the scan's first-14 limit; require full list
    if pairs is None or len(pairs) < int(n):
        rej.append((rel, fn, base, offs, 'partial/unparsed')); continue
    inrec = all(0 <= o < 0x200 for o, _ in pairs)
    strong = {o for o, _ in pairs if o in HIGH}
    allknown = all((o, w) in known for o, w in pairs)
    ok = inrec and (len(strong) >= 2 or (allknown and len(strong) >= 1))
    hi = ok
    last = re.split(r'\.|->', base)[-1]
    if ok and hi:
        acc[rel].append((fn, base))
    else:
        rej.append((rel, fn, base, offs, 'outside record or too few distinctive offsets'))
with open(sys.argv[3], 'w') as f:
    for rel, items in acc.items():
        f.write(f"@file {rel}\n")
        for fn, base in items:
            f.write(f"{fn}:{base} = ControlRecord\n")
        f.write("\n")
print("accepted", sum(len(v) for v in acc.values()), "rejected", len(rej), "known fields", len(known))
for r in rej:
    print("REJECT", *r)
