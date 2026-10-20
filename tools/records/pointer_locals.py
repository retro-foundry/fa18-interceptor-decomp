#!/usr/bin/env python3
"""Turn local `gaddr x = INIT;` cursors into byte pointers.

    pointer_locals.py DIR [--files REL.c,...] [--list]

A local qualifies when its declaration has a single declarator with an
initialiser and every other mention is GAME_REF(T, x), GAME_REF(T, x++) or a
plain advance (`x += n`, `x -= n`, `x++`, `x--`). Then
  gaddr x = INIT;      ->   uint8_t *x = GAME_REF(uint8_t, INIT);
  GAME_REF(T, x)       ->   ((T *)x)
  GAME_REF(T, x++)     ->   ((T *)x++)
and the advances are unchanged, since a byte pointer moves in bytes as the address
did. The one conversion moves from each use to the declaration, so a qualifying
local must see its first use at the function's top level with no `return` between
(the address is converted on the same path the original converted it)."""
import pathlib
import re
import sys

sys.path.insert(0, str(pathlib.Path(__file__).parent))
from retype import functions  # noqa: E402
from hoist_refs import depths  # noqa: E402


def plan_function(body):
    dep = depths(body)
    out = []
    for m in re.finditer(r'(?:(?<=[;{}])|^)([ \t]*)gaddr\s+(\w+)\s*=\s*([^;,]*?);', body, re.M):
        nm = m[2]
        if dep[m.start()] != 0:
            continue
        decl_end = m.end()
        # every mention of the name after its declaration
        mentions = list(re.finditer(r'(?<![\w.>])%s\b' % re.escape(nm), body))
        if any(x.start() < m.start(2) for x in mentions):
            continue            # shadowing or an earlier use of another variable of this name
        refs = []
        ok = True
        for x in mentions:
            if x.start() == m.start(2):
                continue
            a = body.rfind('GAME_REF(', 0, x.start())
            r = re.compile(r'GAME_REF\(\s*(\w+)\s*,\s*%s(\+\+)?\s*\)' % re.escape(nm)).match(body, a) if a >= 0 else None
            if r and r.start() <= x.start() < r.end():
                refs.append(r)
                continue
            if re.compile(r'%s\s*(?:\+=|-=|\+\+|--)' % re.escape(nm)).match(body, x.start()) or \
               re.compile(r'(?:\+\+|--)\s*$').search(body[max(0, x.start() - 3):x.start()]):
                continue
            ok = False
            break
        if not ok or not refs:
            continue
        first = min(r.start() for r in refs)
        types = {r[1] for r in refs}
        if dep[first] != 0 or re.search(r'\breturn\b', body[decl_end:first]):
            continue
        out.append((m, nm, refs))
    return out


def apply(text):
    out, last, count = [], 0, 0
    for name, static, params, body, start, end, m0 in functions(text):
        if body is None:
            continue
        plan = plan_function(body)
        if not plan:
            continue
        edits = []          # (start, end, replacement), applied last to first
        for m, nm, refs in plan:
            for r in refs:
                T, inc = r[1], r[2] or ''
                edits.append((r.start(), r.end(), f'(({T} *){nm}{inc})'))
            edits.append((m.start(), m.end(), f'{m[1]}uint8_t *{nm} = GAME_REF(uint8_t, {m[3]});'))
            count += 1
        new = body
        for s, e, rep in sorted(edits, reverse=True):
            new = new[:s] + rep + new[e:]
        out.append(text[last:m0.end()])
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
    print(total, 'converted')


if __name__ == '__main__':
    a = sys.argv[2:]
    only, lst = None, False
    if '--list' in a:
        a.remove('--list'); lst = True
    if '--files' in a:
        i = a.index('--files'); only = set(a[i + 1].split(',')); del a[i:i + 2]
    main(sys.argv[1], only, lst)
