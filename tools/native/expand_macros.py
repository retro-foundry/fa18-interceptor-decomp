#!/usr/bin/env python3
"""Expand the function-like work-register macros of a flight source in place, from its own #define lines.

    expand_macros.py FILE.c FIRST_DEFINE_LINE LAST_DEFINE_LINE

Each `#define NAME(params) do { BODY } while(0)` (or `((void)0)`) in the line range is expanded at its call sites and
the defines are removed: a body that declares a temporary stays a block, a single statement becomes a plain statement,
and the no-op checks (`((void)0)`) vanish. Check the result with tools/native/asm_snapshot.sh.
"""
import re, sys

path, first, last = sys.argv[1], int(sys.argv[2]), int(sys.argv[3])
lines = open(path).read().split('\n')
defs = {}
for ln in lines[first - 1:last]:
    m = re.match(r'#define (\w+)\(([^)]*)\)\s+(.*)$', ln)
    if not m:
        raise SystemExit('not a function-like define: ' + ln)
    name, params, body = m[1], [p.strip() for p in m[2].split(',')], m[3].strip()
    d = re.match(r'do ?\{ ?(.*?) ?\} ?while ?\(0\)$', body) or re.match(r'do (.*;) while\(0\)$', body)
    if d:
        inner = d[1].strip()
        body = ('{ ' + inner + ' }') if re.match(r'(u?int\d+_t|unsigned|int) \w+=', inner) or inner.count(';') > 1 else inner
    elif body == '((void)0)':
        body = ''
        d = True
    defs[name] = (params, body, bool(d))
text = '\n'.join(lines[:first - 1] + lines[last:])

def split_args(s):
    args, depth, cur, i = [], 0, '', 0
    while i < len(s):
        c = s[i]
        if c in '([{': depth += 1
        elif c in ')]}': depth -= 1
        if c == ',' and depth == 0: args.append(cur); cur = ''
        else: cur += c
        i += 1
    args.append(cur)
    return [a.strip() for a in args]

def find_close(s, i):   # s[i] == '('
    depth = 0
    j = i
    while j < len(s):
        if s[j] == '(': depth += 1
        elif s[j] == ')':
            depth -= 1
            if depth == 0: return j
        elif s[j] in '"\'':
            q = s[j]; j += 1
            while s[j] != q:
                if s[j] == '\\': j += 1
                j += 1
        j += 1
    raise SystemExit('unbalanced')

pat = re.compile(r'(?<![\w.>])(' + '|'.join(sorted(defs, key=len, reverse=True)) + r')\(')
def expand(s):
    out, pos = '', 0
    while True:
        m = pat.search(s, pos)
        if not m: return out + s[pos:]
        close = find_close(s, m.end() - 1)
        params, body, stmt = defs[m[1]]
        args = [expand(a) for a in split_args(s[m.end():close])]
        if len(args) != len(params): raise SystemExit('arity of %s: %s' % (m[1], s[m.start():close + 1]))
        sub = dict(zip(params, args))
        # parameters are whole words; `w.f` style field parameters appear after `w.`
        res = re.sub(r'\b(' + '|'.join(map(re.escape, params)) + r')\b', lambda g: sub[g[1]], body)
        before = (out + s[pos:m.start()]).rstrip(' \t')
        end = close + 1
        if stmt and s[end:end + 1] == ';':   # the body is a whole statement: it carries its own terminator
            if res == '':
                if before == '' or before[-1] in ';{}:\n':   # a free-standing check: drop it with its ';'
                    end += 1
                    while s[end:end + 1] == ' ': end += 1
                else:
                    res = ''        # `if(c) CHECK;`: keep the ';'
            else:
                end += 1
        out += s[pos:m.start()] + res
        pos = end
open(path, 'w').write(expand(text))
