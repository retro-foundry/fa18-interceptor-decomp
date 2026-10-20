#!/usr/bin/env python3
"""Remove `T *x_ref = y;` once y is itself a `T *` that nothing assigns after the alias.

    drop_aliases.py DIR

Left behind when a handle that hoist_refs.py had already given a pointer is itself retyped
to a pointer. The alias line goes and x_ref becomes y in the rest of the function."""
import pathlib
import re
import sys

sys.path.insert(0, str(pathlib.Path(__file__).parent))
from retype import functions  # noqa: E402

ALIAS = re.compile(r'^([ \t]*)(\w+) \*(\w+_\w+) = (\w+);[ \t]*\n', re.M)


def fix(body, params):
    changed = 0
    pos = 0
    while True:
        m = ALIAS.search(body, pos)
        if not m:
            return body, changed
        T, v, y = m[2], m[3], m[4]
        pos = m.end()
        declared = re.search(r'(?<![\w])%s\s*\*\s*%s\b' % (re.escape(T), re.escape(y)), body[:m.start()]) or \
            any(re.search(r'%s\s*\*\s*%s\s*$' % (re.escape(T), re.escape(y)), p) for p in params)
        rest = body[m.end():]
        if not declared:
            continue
        if re.search(r'(?<![\w.>])(?:%s|%s)\s*(?:=(?!=)|[-+*/&|^]=|\+\+|--)|&\s*(?:%s|%s)\b' % ((re.escape(y), re.escape(v)) * 2), rest):
            continue
        # the alias must be at the function's top level so its scope covers the rest
        if body[:m.start()].count('{') != body[:m.start()].count('}'):
            continue
        body = body[:m.start()] + re.sub(r'\b%s\b' % re.escape(v), y, rest)
        pos = m.start()
        changed += 1


def main(root):
    total = 0
    for path in sorted(pathlib.Path(root).rglob('*.c')):
        text = path.read_text()
        out, last, n = [], 0, 0
        for name, static, params, body, start, end, m in functions(text):
            if body is None:
                continue
            new, c = fix(body, params)
            if c:
                out.append(text[last:m.end()]); out.append(new); last = end; n += c
        out.append(text[last:])
        if n:
            path.write_text(''.join(out)); total += n; print(path, n)
    print(total, 'aliases dropped')


if __name__ == '__main__':
    main(sys.argv[1])
