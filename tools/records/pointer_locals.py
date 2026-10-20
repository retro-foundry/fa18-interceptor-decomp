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
from hoist_refs import depths, enclosing_block, jump_hazard, param_names, KEYWORDS  # noqa: E402

NESTED = False      # --nested: also locals declared inside a block (the address is a valid table value)
MAX_READS = 2       # a plain read becomes GAME_ADDR_OF(x), so keep them few


def classify(body, nm, start):
    """Mentions of nm at or after offset start, as (kind, match): 'ref' GAME_REF(T, nm[++]),
    'adv' an advance, 'read' any other plain read; None when one is not understood."""
    ref_re = re.compile(r'GAME_REF\(\s*(\w+)\s*,\s*%s(\+\+)?\s*\)' % re.escape(nm))
    adv_re = re.compile(r'%s\s*(?:\+=|-=|\+\+|--)' % re.escape(nm))
    off_re = re.compile(r'GAME_PTR\(\s*(\w+)\s*,\s*%s\s*([+-])\s*(\d+)u?\s*\)' % re.escape(nm))
    out, spans = [], []
    for r in ref_re.finditer(body, start):
        out.append(('ref', r.start(), r.end(), r)); spans.append((r.start(), r.end()))
    for r in off_re.finditer(body, start):
        out.append(('refoff', r.start(), r.end(), r)); spans.append((r.start(), r.end()))
    for x in re.finditer(r'(?<![\w.>])%s\b' % re.escape(nm), body[start:]):
        s = x.start() + start
        if any(a <= s < b for a, b in spans):
            continue
        if adv_re.match(body, s) or re.search(r'(?:\+\+|--)\s*$', body[max(0, s - 3):s]):
            out.append(('adv', s, s + len(nm), x)); continue
        before = body[max(0, s - 24):s]
        after = body[s + len(nm):s + len(nm) + 4]
        if re.search(r'&\s*$', before) or re.match(r'\s*(?:=(?!=)|\[|\.|->)', after) or re.search(r'GAME_(?:REF|PTR|ARG|ADDR)\(\s*\w+\s*,\s*$', before):
            return None             # address taken, assigned, indexed or handed to a macro we do not rewrite
        out.append(('read', s, s + len(nm), x))
    return out


def statement_start(body, dep, p):
    """Start of the unconditional top-level statement holding offset p, or None."""
    if dep[p] != 0:
        return None
    s = p
    while s > 0 and body[s - 1] not in ';{}':
        s -= 1
    if s > 0 and body[s - 1] == '{':
        before = body[:s - 1].rstrip()
        if not (before.endswith(')') or before.endswith('else') or before.endswith('do')):
            return None
    prefix = body[s:p]
    first = re.match(r'\s*(\w+)', prefix)
    if first and first[1] in KEYWORDS:
        return None
    if '&&' in prefix or '||' in prefix or '?' in prefix or ':' in prefix.replace('::', '') or prefix.count('(') != prefix.count(')'):
        return None
    return s


class Decl:
    def __init__(self, indent, name, init, start, end, name_start):
        self.indent, self.name, self.init, self._s, self._e, self._n = indent, name, init, start, end, name_start
    def start(self, g=0): return self._n if g == 2 else self._s
    def end(self): return self._e
    def __getitem__(self, g): return {1: self.indent, 2: self.name, 3: self.init}[g]


def decls(body):
    """`gaddr x = INIT;` declarations with one declarator (the initialiser may contain commas)."""
    for m in re.finditer(r'(?:(?<=[;{}])|^)([ \t]*)gaddr\s+(\w+)\s*=\s*', body, re.M):
        i, d = m.end(), 0
        while i < len(body):
            c = body[i]
            d += (c in '([{') - (c in ')]}')
            if d < 0 or (d == 0 and c in ';,'):
                break
            i += 1
        if i < len(body) and body[i] == ';':
            yield Decl(m[1], m[2], body[m.end():i], m.start(), i + 1, m.start(2))


def plan_function(body, params):
    dep = depths(body)
    out = []
    # locals: `gaddr x = INIT;` at the top level
    for m in decls(body):
        nm = m[2]
        if (dep[m.start()] != 0 and not NESTED) or re.search(r'(?<![\w.>])%s\b' % re.escape(nm), body[:m.start(2)]):
            continue
        uses = classify(body, nm, m.end())
        if not uses or sum(u[0] == 'read' for u in uses) > MAX_READS:
            continue
        refs = [u[3] for u in uses if u[0] == 'ref']
        if not refs:
            continue
        first = min(r.start() for r in refs)
        if (dep[first] != dep[m.start()] and not NESTED) or (dep[first] != 0 and not NESTED) or re.search(r'\breturn\b', body[m.end():first]):
            continue
        if jump_hazard(body, m.end(), enclosing_block(body, dep, m.start())[1]):
            continue
        out.append(('local', m, nm, uses, None))
    # parameters not touched before the first dereference
    for nm, prm in zip(param_names(params), params):
        if not nm or not re.fullmatch(r'\s*gaddr\s+%s\s*' % re.escape(nm), prm):
            continue
        uses = classify(body, nm, 0)
        refs = [u[3] for u in uses or [] if u[0] == 'ref']
        if not refs or sum(u[0] == 'read' for u in uses) > MAX_READS:
            continue
        if len(refs) < 2 and not any(u[0] == 'adv' for u in uses):
            continue            # one dereference: the pointer would only move the conversion
        first = min(r.start() for r in refs)
        if any(u[1] < first for u in uses if u[0] != 'ref'):
            continue
        s = statement_start(body, dep, first)
        if s is None:
            continue
        if jump_hazard(body, s, len(body)):
            continue
        out.append(('param', None, nm, uses, s))
    return out


def apply(text):
    out, last, count = [], 0, 0
    for name, static, params, body, start, end, m0 in functions(text):
        if body is None or not body.startswith('\n'):
            continue            # leave one-line helpers alone
        plan = plan_function(body, params)
        if not plan:
            continue
        edits = []          # (start, end, replacement), applied last to first
        for kind, m, nm, uses, s in plan:
            var = nm if kind == 'local' else f'{nm}_p'
            for k, s0, e0, x in uses:
                if k == 'ref':
                    edits.append((s0, e0, f'(({x[1]} *){var}{x[2] or ""})'))
                elif k == 'refoff':
                    edits.append((s0, e0, f'(({x[1]} *)({var} {x[2]} {x[3]}))'))
                elif k == 'adv':
                    if var != nm:
                        edits.append((s0, e0, var))
                else:
                    edits.append((s0, e0, f'GAME_ADDR_OF({var})'))
            if kind == 'local':
                edits.append((m.start(), m.end(), f'{m[1]}uint8_t *{nm} = GAME_REF(uint8_t, {m[3]});'))
            else:
                edits.append((s, s, f'uint8_t *{var} = GAME_REF(uint8_t, {nm});\n' + (re.match(r'[ \t]*', body[body.rfind("\n", 0, s) + 1:])[0])))
            count += 1
        new = body
        for s0, e0, rep in sorted(edits, key=lambda e: (e[0], e[1]), reverse=True):
            new = new[:s0] + rep + new[e0:]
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
    if '--nested' in a:
        a.remove('--nested'); NESTED = True
    if '--list' in a:
        a.remove('--list'); lst = True
    if '--files' in a:
        i = a.index('--files'); only = set(a[i + 1].split(',')); del a[i:i + 2]
    main(sys.argv[1], only, lst)
