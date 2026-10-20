#!/usr/bin/env python3
"""Split `gaddr a = X, b = Y;` into one declaration per line, so each name can be retyped.

    split_decls.py DIR [--files REL.c,...] [--list]

Only statements that start with `gaddr` (or `const gaddr`) and whose declarators are all
`name` or `name = expression` are touched. Object code does not change (objdiff.sh)."""
import pathlib
import re
import sys

START = re.compile(r'(?:(?<=[;{}])|^)([ \t]*)((?:const\s+)?gaddr)\s+(?=\w+\s*(?:=|,|;))', re.M)


def declaration(text, i):
    """(end of the statement, declarators) from offset i, or None."""
    parts, d, start = [], 0, i
    while i < len(text):
        c = text[i]
        if c in '([{':
            d += 1
        elif c in ')]}':
            d -= 1
            if d < 0:
                return None
        elif d == 0 and c in ',;':
            parts.append(text[start:i].strip())
            start = i + 1
            if c == ';':
                return i + 1, parts
        i += 1
    return None


def split(text):
    out, last, n = [], 0, 0
    for m in START.finditer(text):
        if m.start() < last:
            continue
        r = declaration(text, m.end())
        if not r or len(r[1]) < 2:
            continue
        end, parts = r
        if not all(re.fullmatch(r'\w+(?:\s*=\s*[^=].*)?', p, re.S) for p in parts):
            continue
        out.append(text[last:m.start()])
        out.append('\n'.join(f'{m[1]}{m[2]} {p};' for p in parts))
        last = end
        n += 1
    out.append(text[last:])
    return ''.join(out), n


def main(root, only, list_only):
    total = 0
    for path in sorted(pathlib.Path(root).rglob('*.c')):
        rel = path.relative_to(root).as_posix()
        if only is not None and rel not in only:
            continue
        text = path.read_text()
        new, n = split(text)
        if n:
            total += n
            print(rel, n)
            if not list_only:
                path.write_text(new)
    print(total, 'split')


if __name__ == '__main__':
    a = sys.argv[2:]
    only, lst = None, False
    if '--list' in a:
        a.remove('--list'); lst = True
    if '--files' in a:
        i = a.index('--files'); only = set(a[i + 1].split(',')); del a[i:i + 2]
    main(sys.argv[1], only, lst)
