#!/usr/bin/env python3
"""ternary.py SRC : rd_/wr_ whose address is chosen by a condition become a condition
choosing between two plain reads/writes:   rd_u8(c ? A : B)  ->  (c ? rd_u8(A) : rd_u8(B))
Only one branch ever runs, and a read has no side effect, so this is the same program."""
import os, re, sys
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import recfix
from recfix import CALL, split_args, source_files


def top_split(s, ch):
    """index of the first top-level ch in s (outside brackets/strings), or -1"""
    d = 0
    for i, c in enumerate(s):
        if c in '([':
            d += 1
        elif c in ')]':
            d -= 1
        elif c == ch and d == 0:
            return i
    return -1


def variants(a0):
    """-> (cond, a, b) when arg0 is, or starts with a parenthesised, ternary; else None"""
    s = a0.strip()
    q = top_split(s, '?')
    if q >= 0:                                    # arg0 itself is  c ? a : b
        rest = s[q + 1:]
        # the matching ':' is the first top-level one that is not part of a nested ?:
        depth, i = 0, 0
        for i, c in enumerate(rest):
            if c in '([':
                depth += 1
            elif c in ')]':
                depth -= 1
            elif c == '?' and depth == 0:
                depth += 100                       # nested ternary: skip its ':'
            elif c == ':' and depth >= 100:
                depth -= 100
            elif c == ':' and depth == 0:
                return s[:q].strip(), rest[:i].strip(), rest[i + 1:].strip()
        return None
    m = re.match(r'^\(([^()]*(?:\([^()]*\)[^()]*)*)\)(.*)$', s, re.S)   # (c ? a : b) + suffix
    if m and top_split(m.group(1), '?') >= 0 and m.group(2).strip()[:1] in '+-':
        v = variants(m.group(1))
        if v:
            c, a, b = v
            return c, a + m.group(2), b + m.group(2)
    return None


def rewrite(text):
    out, pos, n = [], 0, 0
    for m in CALL.finditer(text):
        if m.start() < pos:
            continue                               # inside a call already rewritten
        args, end = split_args(text, m.end())
        if not args:
            continue
        a0 = text[args[0][0]:args[0][1]]
        v = variants(a0)
        if not v:
            continue
        c, a, b = v
        fn = m.group(0)[:-1].strip()               # e.g. rd_u16 / wr_u32
        extra = ''.join(text[x - 1:y] if False else ',' + text[x:y] for x, y in args[1:])
        first = f"{fn}({a}{extra})"
        second = f"{fn}({b}{extra})"
        out.append(text[pos:m.start()])
        out.append(f"(({c}) ? {first} : {second})")
        pos = end + 1
        n += 1
    out.append(text[pos:])
    return ''.join(out), n


if __name__ == '__main__':
    src = sys.argv[1]
    total = 0
    for rel, p in source_files(src):
        if rel in ('game/memory.h', 'game/record.h') or rel.endswith(('_records.h', '_layouts.h', 'game/records.h', 'game_vars.h', 'shapes.h')):
            continue
        t = open(p).read()
        for _ in range(4):                          # nested ternaries / several per line
            t2, n = rewrite(t)
            if not n:
                break
            t, total = t2, total + n
        if t != open(p).read():
            open(p, 'w').write(t)
    print("ternary-distributed", total)
