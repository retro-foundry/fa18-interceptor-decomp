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


def jump_hazard(body, s, c):
    """True when a goto before offset s targets a label between s and c (the end of the block the new
    declaration lives in): the jump would skip the declaration and leave the pointer unset."""
    before = set(re.findall(r'\bgoto\s+(\w+)', body[:s]))
    if not before:
        return False
    return any(m[1] in before for m in re.finditer(r'(?m)^[ \t]*(\w+):(?!:)', body[s:c]))


def param_names(params):
    names = []
    for prm in params:
        m = re.search(r'(\w+)\s*(?:\[[^\]]*\])?\s*$', prm.strip())
        names.append(m[1] if m else None)
    return names


def enclosing_block(body, dep, p):
    """(open, close) offsets of the innermost block holding offset p, or (-1, len)."""
    d = dep[p]
    o = p
    while o >= 0 and not (body[o] == '{' and dep[o] == d - 1):
        o -= 1
    if d == 0:
        return -1, len(body)
    c = p
    while c < len(body) and not (body[c] == '}' and dep[c] == d - 1):
        c += 1
    return o, c


def stable_names(body, params):
    """Parameters never modified, and locals whose only assignment is their declaration:
    name -> offset after which the value is final (0 for a parameter)."""
    out = {}
    for nm in param_names(params):
        if nm and not modified(body, nm):
            out[nm] = 0
    for m in re.finditer(r'(?:^|[;{}\n])[ \t]*(?:const\s+)?(?:u?int(?:8|16|32)_t|gaddr|int|unsigned)\s+(\w+)\s*=[^=;]', body):
        nm = m[1]
        if nm in out or modified(body, nm):
            continue
        if len(re.findall(r'(?<![\w.>])%s\s*=(?!=)' % re.escape(nm), body)) != 1:
            continue
        if len(re.findall(r'(?:u?int(?:8|16|32)_t|gaddr|int|unsigned)\s+%s\b' % re.escape(nm), body)) != 1:
            continue
        out[nm] = body.find(';', m.end())
    return out


def hoist(body, params):
    dep = depths(body)
    done = []
    taken = []          # spans already rewritten, so two hoists never overlap
    for nm, final in stable_names(body, params).items():
        uses = {}
        for m in re.finditer(r'GAME_REF\(\s*(\w+)\s*,\s*%s\s*\)' % re.escape(nm), body):
            uses.setdefault(m[1], []).append(m)
        for T, ms in uses.items():
            p = ms[0].start()
            if p < final:
                continue
            o, c = enclosing_block(body, dep, p)
            if final and not (o < final < c or o == -1):
                continue        # declared in another block
            inside = [m for m in ms if m.start() < c]
            if len(inside) < 2:
                continue
            s = p
            while s > o + 1 and body[s - 1] not in ';{}':
                s -= 1
            if s > 0 and body[s - 1] == '{':
                before = body[:s - 1].rstrip()
                if not (before.endswith(')') or before.endswith('else') or before.endswith('do')):
                    continue        # an initializer list, not a block
            prefix = body[s:p]
            first = re.match(r'\s*(\w+)', prefix)
            if first and first[1] in KEYWORDS:
                continue
            if '&&' in prefix or '||' in prefix or '?' in prefix or ':' in prefix.replace('::', ''):
                continue
            if prefix.count('(') != prefix.count(')'):
                continue
            if jump_hazard(body, s, c):
                continue
            var = f'{nm}_ref' if len(uses) == 1 else f'{nm}_{T.lower()}'
            if re.search(r'\b%s\b' % var, body) or any(s < b and a < c for a, b in taken for _ in [0] if a < s < b):
                continue
            done.append((s, nm, T, var, inside))
            taken.append((s, c))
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
            ls = new.rfind('\n', 0, ins) + 1
            ind = re.match(r'[ \t]*', new[ls:])[0]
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
