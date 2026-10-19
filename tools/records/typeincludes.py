#!/usr/bin/env python3
"""Give each header the include that defines the record types it now names."""
import pathlib
import re
import sys

root = pathlib.Path(sys.argv[1])
defs = {}
for p in root.rglob('*.h'):
    for m in re.finditer(r'^\} (\w+);\nGAME_RECORD_SIZE', p.read_text(), re.M):
        defs[m[1]] = p.relative_to(root).as_posix()
for p in sorted(root.rglob('*.h')):
    rel = p.relative_to(root).as_posix()
    t = p.read_text()
    need = {defs[T] for T in re.findall(r'\b(\w+) \*', t) if T in defs and defs[T] != rel and f'"{defs[T]}"' not in t}
    if need:
        m = re.search(r'^#define \w+\n', t, re.M)
        if m:
            p.write_text(t[:m.end()] + ''.join(f'#include "{h}"\n' for h in sorted(need)) + t[m.end():])
            print(rel, sorted(need))
