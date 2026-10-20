#!/usr/bin/env python3
"""Check that the only change to the working tree since REV is hoist_refs.py's.

    verify_hoist.py REV [FILE...]

Undoes the changes of hoist_refs.py (`T *v = GAME_REF(T, p);` declarations) and
pointer_locals.py (byte-pointer cursors), in both
the file at REV and the working copy (removes it and puts GAME_REF(T, p) back in place
of v), and requires the two results to be equal, byte for byte. Anything else that changed shows up as a difference."""
import re
import subprocess
import sys

# a declaration on a line of its own, or following another statement on the line
DECL = re.compile(r'(?:^([ \t]*)|(?<=[;{}])())(\w+) \*(\w+_(?:ref|\w+)) = GAME_REF\(\3, ([^;\n]+?)\);\n[ \t]*', re.M)


CURSOR = re.compile(r'^([ \t]*)uint8_t \*(\w+) = GAME_REF\(uint8_t, ([^;]*)\);', re.M)


def undo_cursors(text):
    """pointer_locals.py: byte-pointer cursors back to gaddr locals and GAME_REF uses."""
    pos = 0
    while True:
        m = CURSOR.search(text, pos)
        if not m:
            return text
        nm = m[2]
        end = text.find('\n}\n', m.end())
        end = len(text) if end < 0 else end
        rest = re.sub(r'\(\((\w+) \*\)%s(\+\+)?\)' % re.escape(nm), lambda r: f'GAME_REF({r[1]}, {nm}{r[2] or ""})', text[m.end():end])
        rest = re.sub(r'\(\((\w+) \*\)\(%s ([+-]) (\d+)\)\)' % re.escape(nm), lambda r: f'GAME_PTR({r[1]}, {nm} {r[2]} {r[3]})', rest)
        rest = rest.replace(f'GAME_ADDR_OF({nm})', nm)
        text = text[:m.start()] + f'{m[1]}gaddr {nm} = {m[3]};' + rest + text[end:]
        pos = m.start() + 1


PARAM = re.compile(r'(?:^([ \t]*)|(?<=[;{}]))uint8_t \*(\w+)_p = GAME_REF\(uint8_t, \2\);\n[ \t]*', re.M)


def undo_params(text):
    """pointer_locals.py: a parameter's byte pointer back to the parameter."""
    pos = 0
    while True:
        m = PARAM.search(text, pos)
        if not m:
            return text
        nm = m[2]
        end = text.find('\n}\n', m.end())
        end = len(text) if end < 0 else end
        rest = re.sub(r'\(\((\w+) \*\)%s_p(\+\+)?\)' % re.escape(nm), lambda r: f'GAME_REF({r[1]}, {nm}{r[2] or ""})', text[m.end():end])
        rest = rest.replace(f'GAME_ADDR_OF({nm}_p)', nm)
        rest = re.sub(r'\b%s_p\b' % re.escape(nm), nm, rest)
        lead = m[1] or ''
        text = text[:m.start()] + lead + rest + text[end:]
        pos = m.start() + len(lead)


def undo(text):
    text = undo_params(text)
    text = re.sub(r'\bgaddr (\w+)\s*=\s*', r'gaddr \1 = ', undo_cursors(text))   # the tool spaces the `=`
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
