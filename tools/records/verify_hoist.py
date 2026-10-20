#!/usr/bin/env python3
"""Check that the only change to the working tree since REV is hoist_refs.py's.

    verify_hoist.py REV [FILE...]

Undoes every `T *v = GAME_REF(T, p);` declaration that hoist_refs.py wrote (removes
it and puts GAME_REF(T, p) back in place of v) and requires the result to equal the
file at REV, byte for byte. Anything else that changed shows up as a difference."""
import re
import subprocess
import sys

DECL = re.compile(r'^([ \t]*)(\w+) \*(\w+_(?:ref|\w+)) = GAME_REF\(\2, (\w+)\);\n[ \t]*', re.M)


def main(rev, files):
    if not files:
        files = subprocess.check_output(['git', 'diff', '--name-only', rev, '--', 'src/*.c'], text=True).split()
    bad = 0
    for f in files:
        old = subprocess.check_output(['git', 'show', f'{rev}:{f}'], text=True)
        new = open(f).read()
        pos = 0
        while True:
            m = DECL.search(new, pos)
            if not m:
                break
            T, var, nm = m[2], m[3], m[4]
            end = new.find('\n}\n', m.end())      # the variable lives to the end of its function
            end = len(new) if end < 0 else end
            rest = re.sub(r'\b%s\b' % re.escape(var), f'GAME_REF({T}, {nm})', new[m.end():end])
            new = new[:m.start()] + m[1] + rest + new[end:]
            pos = m.start() + len(m[1])
        if new == old:
            print('ok     ', f)
        else:
            bad += 1
            print('DIFFERS', f)
    print(len(files) - bad, 'ok,', bad, 'differ')
    return bad != 0


if __name__ == '__main__':
    sys.exit(main(sys.argv[1], sys.argv[2:]))
