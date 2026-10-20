#!/usr/bin/env python3
"""Hoist repeated GAME_REF(T, param) in a function into one pointer.

    hoist_refs.py DIR [--files REL.c,...] [--list]

For each function parameter that is never modified and is used as
GAME_REF(T, param) at least twice for the same T, declare `T *param_ref =
GAME_REF(T, param);` just before the statement holding the first use and use it
for them all. The declaration goes there only when that statement runs
unconditionally at the function's top level (not nested in a block, not behind
if/else/loops/switch labels or a && || ?: in front of the use), so the address
is converted exactly when the original first converted it: GAME_REF on an
invalid address can fault, and a hoist must not add a conversion on a path that
never made one. A parameter's value cannot change between uses, so the pointer
is the same one every use computed."""
import pathlib
import re
import sys

sys.path.insert(0, str(pathlib.Path(__file__).parent))
from structify import skip  # noqa: E402
from retype import functions  # noqa: E402
from retype_typed import modified  # noqa: E402

KEYWORDS = ('if', 'else', 'while', 'for', 'switch', 'case', 'default', 'do', 'return', 'goto')


def depths(body):
    """Brace depth at each offset of body, ignoring comments and strings."""
    out, d, i, n = [0] * (len(body) + 1), 0, 0, len(body)
    while i < n:
        j = skip(body, i)
        if j != i:
            for k in range(i, j):
                out[k] = d
            i = j
            continue
        c = body[i]
        if c == '{':
            out[i] = d
            d += 1
        elif c == '}':
            d -= 1
            out[i] = d
        else:
            out[i] = d
        i += 1
    out[n] = d
    return out


def param_names(params):
    names = []
    for prm in params:
        m = re.search(r'(\w+)\s*(?:\[[^\]]*\])?\s*$', prm.strip())
        names.append(m[1] if m else None)
    return names


def hoist(body, params):
    dep = depths(body)
    done = []
    for nm in param_names(params):
        if not nm or modified(body, nm):
            continue
        uses = {}
        for m in re.finditer(r'GAME_REF\(\s*(\w+)\s*,\s*%s\s*\)' % re.escape(nm), body):
            uses.setdefault(m[1], []).append(m)
        for T, ms in uses.items():
            if len(ms) < 2:
                continue
            p = ms[0].start()
            if dep[p] != 0:
                continue
            s = p
            while s > 0 and body[s - 1] not in ';{}':
                s -= 1
            prefix = body[s:p]
            first = re.match(r'\s*(\w+)', prefix)
            if first and first[1] in KEYWORDS:
                continue
            if '&&' in prefix or '||' in prefix or '?' in prefix or ':' in prefix.replace('::', ''):
                continue
            if prefix.count('(') != prefix.count(')') and re.search(r'\b(?:if|while|for|switch)\s*\($', prefix.rstrip()[:prefix.rstrip().rfind('(') + 1] if '(' in prefix else ''):
                continue
            var = f'{nm}_ref' if len(uses) == 1 else f'{nm}_{T.lower()}'
            if re.search(r'\b%s\b' % var, body):
                continue
            done.append((s, nm, T, var, ms))
    return done


def apply(text):
    out, last, count = [], 0, 0
    for name, static, params, body, start, end, m in functions(text):
        if body is None or not body.startswith('\n') or not text[end:end + 2].startswith('}\n'):
            continue        # one-line helpers stay as they are
        plan = hoist(body, params)
        if not plan:
            continue
        # apply right to left within the body so offsets stay valid
        new = body
        for s, nm, T, var, ms in sorted(plan, key=lambda x: -x[0]):
            for mm in sorted(ms, key=lambda x: -x.start()):
                new = new[:mm.start()] + var + new[mm.end():]
            decl = f'{T} *{var} = GAME_REF({T}, {nm});'
            ins = s
            while ins < len(new) and new[ins] in ' \t\n':
                ins += 1
            ind = new[new.rfind('\n', 0, ins) + 1:ins]
            new = new[:ins] + decl + '\n' + ind + new[ins:]
            count += 1
        out.append(text[last:m.end()])
        out.append(new)
        last = end
    out.append(text[last:])
    return ''.join(out), count


def main(root, only, list_only):
    total = 0
    for path in sorted(pathlib.Path(root).rglob('*.c')):
        rel = path.relative_to(root).as_posix()
        if only is not None and rel not in only:
            continue
        text = path.read_text()
        new, n = apply(text)
        if n:
            total += n
            print(rel, n)
            if not list_only:
                path.write_text(new)
    print(total, 'hoisted')


if __name__ == '__main__':
    a = sys.argv[2:]
    only, lst = None, False
    if '--list' in a:
        a.remove('--list'); lst = True
    if '--files' in a:
        i = a.index('--files'); only = set(a[i + 1].split(',')); del a[i:i + 2]
    main(sys.argv[1], only, lst)
