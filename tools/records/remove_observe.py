#!/usr/bin/env python3
"""Remove the instruction-level `observe` hooks from the transliterated routines.

    remove_observe.py DIR

Deletes every call of a plain `observe(...)` function (as a statement when it is
one, else `((void)0)`), the static helper definitions, and the `observe`
callback fields of the hook structs. Files in KEEP use a live observer."""
import pathlib
import re
import sys

sys.path.insert(0, str(pathlib.Path(__file__).parent))
from structify import skip, split_call  # noqa: E402
from retype import idents, matching  # noqa: E402

KEEP = {'render/model.c', 'game/main_loop_timers.c', 'game/main_loop_timers.h'}


def remove_calls(text):
    out, last, count = [], 0, 0
    for s, e, name in list(idents(text)):
        if name != 'observe' or s < last:
            continue
        before = text[:s].rstrip()
        if before.endswith('.') or before.endswith('->'):
            continue
        k = e
        while k < len(text) and text[k] in ' \t':
            k += 1
        if k >= len(text) or text[k] != '(':
            continue
        ls = text.rfind('\n', 0, s) + 1
        if re.fullmatch(r'(?:static\s+)?[A-Za-z_][\w \t\*]*?[ \t\*]', text[ls:s]) and text[ls:s].strip():
            continue                      # the helper's own definition
        args, after = split_call(text, k)
        rest = after
        while rest < len(text) and text[rest] in ' \t':
            rest += 1
        stmt = rest < len(text) and text[rest] == ';' and re.search(r'(^|[;{}])\s*$', text[:s])
        out.append(text[last:s])
        if stmt:
            last = rest + 1
            # swallow trailing spaces left behind on the line
            while last < len(text) and text[last] in ' \t':
                last += 1
            if out[-1].endswith(' ') or out[-1].endswith('\t'):
                out[-1] = out[-1].rstrip(' \t')
                if not out[-1].endswith('\n') and not text[last:last + 1] == '\n':
                    out[-1] += ' '
        else:
            out.append('((void)0)')
            last = after
        count += 1
    out.append(text[last:])
    return ''.join(out), count


def remove_helpers(text):
    pat = re.compile(r'^static\s+(?:inline\s+)?void\s+observe\s*\([^)]*\)\s*\{', re.M)
    while True:
        m = pat.search(text)
        if not m:
            return text
        end = matching(text, m.end() - 1, '{', '}')
        text = text[:m.start()] + text[end + 1:].lstrip('\n')


def main(root):
    total = 0
    for p in sorted(pathlib.Path(root).rglob('*')):
        rel = p.relative_to(root).as_posix()
        if p.suffix not in ('.c', '.h') or rel in KEEP:
            continue
        t = p.read_text()
        n, c = remove_calls(t)
        n = remove_helpers(n)
        n = re.sub(r'^[ \t]*void \(\*observe\)\([^;]*\);[ \t]*\n', '', n, flags=re.M)
        if n != t:
            p.write_text(n)
            total += c
    print(total, 'observe calls removed')


if __name__ == '__main__':
    main(sys.argv[1])
