#!/usr/bin/env python3
"""Check that the only change to the working tree since REV is hoist_refs.py's.

    verify_hoist.py REV [FILE...]

Undoes every `T *v = GAME_REF(T, p);` declaration that hoist_refs.py wrote, in both
the file at REV and the working copy (removes it and puts GAME_REF(T, p) back in place
of v), and requires the two results to be equal, byte for byte. Anything else that changed shows up as a difference."""
import re
import subprocess
import sys

# a declaration on a line of its own, or following another statement on the line
DECL = re.compile(r'(?:^([ \t]*)|(?<=[;{}])())(\w+) \*(\w+_(?:ref|\w+)) = GAME_REF\(\3, (\w+)\);\n[ \t]*', re.M)


def undo(text):
    pos = 0
    while True:
        m = DECL.search(text, pos)
        if not m:
            return text
        T, var, nm = m[3], m[4], m[5]
        end = text.find('\n}\n', m.end())      # the variable lives to the end of its function
        end = len(text) if end < 0 else end
        rest = re.sub(r'\b%s\b' % re.escape(var), f'GAME_REF({T}, {nm})', text[m.end():end])
        lead = m[1] or ''
        text = text[:m.start()] + lead + rest + text[end:]
        pos = m.start() + len(lead)


def main(rev, files):
    if not files:
        files = subprocess.check_output(['git', 'diff', '--name-only', rev, '--', 'src/*.c'], text=True).split()
    bad = 0
    for f in files:
        old = subprocess.check_output(['git', 'show', f'{rev}:{f}'], text=True)
        new = undo(open(f).read())
        old = undo(old)
        if new == old:
            print('ok     ', f)
        else:
            bad += 1
            print('DIFFERS', f)
    print(len(files) - bad, 'ok,', bad, 'differ')
    return bad != 0


if __name__ == '__main__':
    sys.exit(main(sys.argv[1], sys.argv[2:]))
