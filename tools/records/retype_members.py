#!/usr/bin/env python3
"""Retype struct members named NAME from `gaddr` to `ControlRecord *`.

    retype_members.py NAME DIR

Declarations in headers (`gaddr a,NAME,b;` is split) change; every `x.NAME`/`x->NAME`:
  CONTROL_RECORD(x.NAME) -> x.NAME;  `x.NAME = E` -> `x.NAME = CONTROL_RECORD(E)`;
  any other use -> CONTROL_ADDR(x.NAME)."""
import pathlib
import re
import sys

sys.path.insert(0, str(pathlib.Path(__file__).parent))
from structify import skip, split_call  # noqa: E402
from retype import idents, matching  # noqa: E402


def postfix_start(text, dot):
    """Index where the postfix expression ending just before `dot` begins."""
    i = dot
    while i > 0:
        c = text[i - 1]
        if c.isalnum() or c == '_':
            i -= 1
        elif c in ')]':
            close = c
            open_c = '(' if c == ')' else '['
            d, j = 0, i - 1
            while j >= 0:
                if text[j] == close:
                    d += 1
                elif text[j] == open_c:
                    d -= 1
                    if d == 0:
                        break
                j -= 1
            i = j
        elif c == '.' or (c == '>' and i > 1 and text[i - 2] == '-'):
            i -= 2 if c == '>' else 1
        else:
            break
    return i


def expr_end(text, i):
    """End of the expression starting at i: the next top-level , ; or closing bracket."""
    d = 0
    while True:
        k = skip(text, i)
        if k != i:
            i = k
            continue
        c = text[i]
        if c in '([{':
            d += 1
        elif c in ')]}':
            if d == 0:
                return i
            d -= 1
        elif c in ',;' and d == 0:
            return i
        i += 1


def declarations(text, name):
    pat = re.compile(r'^([ \t]*)gaddr\s+([\w, \t]*\b%s\b[\w, \t]*);' % name, re.M)

    def fix(m):
        indent, names = m[1], [n.strip() for n in m[2].split(',')]
        rest = [n for n in names if n != name]
        out = f'{indent}ControlRecord *{name};'
        return (f'{indent}gaddr {", ".join(rest)};\n' if rest else '') + out
    return pat.sub(fix, text)


def uses(text, name):
    out, last = [], 0
    toks = [t for t in idents(text) if t[2] == name]
    for s, e, _ in toks:
        before = text[:s].rstrip()
        if not (before.endswith('.') or before.endswith('->')):
            continue
        if s < last:
            continue
        dot = len(before) - (2 if before.endswith('->') else 1)
        start = postfix_start(text, dot)
        if start == dot and not before.endswith('->') and not text[:dot].strip().endswith((',', '{', '(')):
            continue
        k = e
        while text[k] in ' \t':
            k += 1
        expr = text[start:e]
        if start == dot:                       # designated initialiser `.NAME = E`
            if text[k] == '=' and text[k + 1] != '=':
                end = expr_end(text, k + 1)
                out.append(text[last:k + 1])
                out.append(' CONTROL_RECORD(' + text[k + 1:end].strip() + ')')
                last = end
            continue
        if text[k] == '=' and text[k + 1] != '=':
            end = expr_end(text, k + 1)
            out.append(text[last:k + 1])
            out.append(' CONTROL_RECORD(' + text[k + 1:end].strip() + ')')
            last = end
            continue
        if start >= last:
            wrapped = text[:start].rstrip().endswith('CONTROL_RECORD(') and text[e:].lstrip().startswith(')')
            if wrapped:
                continue                       # handled below
            out.append(text[last:start])
            out.append(f'CONTROL_ADDR({expr})')
            last = e
    out.append(text[last:])
    text = ''.join(out)
    # CONTROL_RECORD(x.NAME) -> x.NAME
    pat = re.compile(r'CONTROL_RECORD\(\s*((?:[A-Za-z_]\w*(?:\[[^\]]*\])?\s*(?:\.|->)\s*)+%s)\s*\)' % name)
    return pat.sub(r'\1', text)


def main(name, root):
    changed = 0
    for p in sorted(pathlib.Path(root).rglob('*')):
        if p.suffix not in ('.c', '.h'):
            continue
        t = p.read_text()
        n = uses(declarations(t, name) if p.suffix == '.h' else t, name)
        n = re.sub(r'CONTROL_RECORD\(CONTROL_ADDR\(([^()]*)\)\)', r'\1', n)
        n = re.sub(r'CONTROL_ADDR\(CONTROL_RECORD\(([^()]*)\)\)', r'\1', n)
        if n != t:
            if 'ControlRecord *' in n and p.suffix == '.h' and '"game/records.h"' not in n:
                m = re.search(r'^#define \w+\n', n, re.M)
                if m:
                    n = n[:m.end()] + '#include "game/records.h"\n' + n[m.end():]
            p.write_text(n)
            changed += 1
    print(changed, 'files changed')


if __name__ == '__main__':
    main(sys.argv[1], sys.argv[2])
