#!/usr/bin/env python3
"""Hoist repeated GAME_REF(T, EXPR) for any side-effect-free EXPR.

    hoist_exprs.py DIR [--files REL.c,...] [--list]

Within one block, uses of the same GAME_REF(T, EXPR) between the first use and the last
share one pointer, `T *v = GAME_REF(T, EXPR);`, declared before the statement that holds
the first. Conditions, all checked on the text:
  - EXPR has no assignment, ++, --, nested GAME_REF or call (CONTROL_ADDR and GAME_ADDR_OF
    are the only calls allowed);
  - in the span from the first use to the last, every variable EXPR mentions appears only
    inside GAME_REF(_, EXPR) uses, so nothing the address is computed from can change;
  - the first use is in a statement that runs unconditionally in its block (see
    hoist_refs.py), so the address is converted where the original first converted it.
Same-address pointers then replace the repeated conversions."""
import pathlib
import re
import sys

sys.path.insert(0, str(pathlib.Path(__file__).parent))
from retype import functions  # noqa: E402
from hoist_refs import depths, enclosing_block, jump_hazard, KEYWORDS, param_names  # noqa: E402
from retype_typed import modified  # noqa: E402

PURE = re.compile(r'[\w\s.*()+\-<>&|^~!]*')
PATH = r'(?<![\w.>])\w+(?:(?:\.|->)\w+)+'
CALLS_OK = {'CONTROL_ADDR', 'GAME_ADDR_OF'}


def close(t, k):
    d = 1
    while d:
        c = t[k]
        d += (c == '(') - (c == ')')
        k += 1
    return k


def refs(body):
    out, i = [], 0
    while True:
        j = body.find('GAME_REF(', i)
        if j < 0:
            return out
        k = close(body, j + 9)
        inner = body[j + 9:k - 1]
        m = re.match(r'\s*(\w+)\s*,\s*(.*)$', inner, re.S)
        if m:
            out.append((j, k, m[1], m[2].strip()))
        i = j + 9


def variables(expr):
    names = set()
    for m in re.finditer(r'(?<![\w.>])([A-Za-z_]\w*)(\s*\()?', expr):
        if m[2]:
            if m[1] not in CALLS_OK:
                return None
        elif not m[1].isupper() and not m[1].startswith('0x'):
            names.add(m[1])
    return names


def own_variables(body, params):
    """Names that are parameters or declared in the function, and never have their address taken."""
    names = {n for n in param_names(params) if n}
    for m in re.finditer(r'(?<![\w.>])(?:[A-Za-z_]\w*[ \t]+)+\**[ \t]*([A-Za-z_]\w*)[ \t]*(?:=(?!=)|;|,|\[)', body):
        names.add(m[1])
    return {n for n in names if not re.search(r'&\s*%s\b' % re.escape(n), body)}


def plan_function(body, params):
    dep = depths(body)
    own = own_variables(body, params)
    stable = {n for n in param_names(params) if n and n in own and not modified(body, n)}   # parameters never assigned
    allrefs = refs(body)
    groups = {}
    for j, k, T, expr in allrefs:
        if 'GAME_REF' in expr or '++' in expr or '--' in expr or re.search(r'[^=!<>]=[^=]', expr) or not PURE.fullmatch(expr):
            continue
        groups.setdefault((T, expr), []).append((j, k))
    plan, claimed = [], []

    def clean(expr, names, p, end):
        """True when nothing EXPR is built from can change between offset p and end."""
        span_text = body[p:end]
        spans = [(j, k) for j, k, _, e in allrefs if e == expr and p <= j < end]
        paths = sorted(set(re.findall(PATH, expr)))
        bare = set(names) - {re.split(r'\.|->', x)[0] for x in paths}
        for path in paths:
            # a field of a local struct: only a store to that field, a store to the whole struct,
            # or taking its address can change it; reads of the other fields are harmless
            root = re.split(r'\.|->', path)[0]
            field = re.split(r'\.|->', path)[-1]
            if '->' in path and set(re.findall(r'\b(\w+)\s*\(', span_text)) - CALLS_OK - {'GAME_REF', 'GAME_PTR', 'CONTROL_RECORD', 'sizeof'}:
                return False        # a call could store through another pointer to the same struct
            cond = (r'(?<![\w.>])%s\s*(?:=(?!=)|[-+*/&|^]=|<<=|>>=|\+\+|--)' % re.escape(path),
                    r'(?:\+\+|--)\s*%s\b' % re.escape(path),
                    r'(?<![\w.>])%s\s*=(?!=)' % re.escape(root),
                    r'&\s*%s\b' % re.escape(root),
                    # the transliterated routines store through macros that name the field bare: L(scene, ...)
                    r'(?<![\w.>])%s\b' % re.escape(field))
            if any(re.search(c, span_text) for c in cond):
                return False
        for nm in bare:
            if nm in stable:
                continue            # an unassigned parameter holds the same value everywhere
            for x in re.finditer(r'(?<![\w.>])%s\b' % re.escape(nm), span_text):
                a0 = x.start() + p
                if not any(s <= a0 < e for s, e in spans):
                    return False
        return True

    for (T, expr), uses in groups.items():
        if len(uses) < 2:
            continue
        names = variables(expr)
        if names is None or not names or not names <= own:
            continue            # a global or a variable another call could change
        i = 0
        while i < len(uses):
            p = uses[i][0]
            o, c = enclosing_block(body, dep, p)
            j = i
            while j + 1 < len(uses) and uses[j + 1][0] < c and clean(expr, names, p, uses[j + 1][1]):
                j += 1
            run = uses[i:j + 1]
            i = j + 1
            if len(run) < 2:
                continue
            end = run[-1][1]
            s = p
            while s > o + 1 and body[s - 1] not in ';{}':
                s -= 1
            if s > 0 and body[s - 1] == '{':
                before = body[:s - 1].rstrip()
                if not (before.endswith(')') or before.endswith('else') or before.endswith('do')):
                    continue
            prefix = body[s:p]
            first = re.match(r'\s*(\w+)', prefix)
            if first and first[1] in KEYWORDS:
                continue
            if '&&' in prefix or '||' in prefix or '?' in prefix or ':' in prefix.replace('::', ''):
                continue
            if jump_hazard(body, s, c):
                continue
            if any(a < end and s < b for a, b in claimed):
                continue                  # overlaps another hoist's span; a later run takes it
            base = re.findall(r'\w+', expr)[-1] if re.fullmatch(r'\w+((?:\.|->)\w+)+', expr) else sorted(names, key=lambda n: (n[0].isupper(), n))[0]
            if re.fullmatch(r'\d+', base) or base.endswith('u'):
                base = sorted(names, key=lambda n: (n[0].isupper(), n))[0]
            var = f'{base}_ref'
            n = 1
            while re.search(r'\b%s\b' % var, body) or any(v == var for *_, v, _ in plan):
                n += 1
                var = f'{base}_ref{n}'
            claimed.append((s, end))
            plan.append((s, T, expr, var, run))
    return plan


def entry_plan(body, params):
    """Hoists to the top of the function for stack-frame parameters. A frame address is valid whenever the
    function runs, so the single conversion at entry cannot fault where the original would not, and no
    jump can skip it. Applies to GAME_REF(T, EXPR) where EXPR is built only from one unassigned parameter
    whose name contains 'frame' and numbers (frame, (frame) - 52u)."""
    dep = depths(body)
    where = {}          # name -> offset after which its value is final (0 for a parameter)
    for n in param_names(params):
        if n and 'frame' in n and not modified(body, n) and not re.search(r'&\s*%s\b' % re.escape(n), body):
            where[n] = 0
    for m in re.finditer(r'(?m)^[ \t]*(?:const\s+)?(?:gaddr|uint32_t)\s+(\w*frame\w*)\s*;', body):
        n = m[1]
        assigns = list(re.finditer(r'(?<![\w.>])%s\s*=(?!=)[^;]*;' % re.escape(n), body))
        if len(assigns) != 1 or modified(body, n) or re.search(r'&\s*%s\b' % re.escape(n), body) or dep[assigns[0].start()] != 0:
            continue
        where[n] = assigns[0].end()
    stable = set(where)
    groups = {}
    for j, k, T, expr in refs(body):
        names = variables(expr)
        if names and len(names) == 1 and names <= stable and not re.search(r'[^\w\s()+\-]', expr):
            groups.setdefault((T, expr), []).append((j, k))
    plan, taken = [], set()
    for (T, expr), uses in groups.items():
        if len(uses) < 2:
            continue
        base = sorted(variables(expr))[0]
        var = f'{base}_ref'
        n = 1
        while re.search(r'\b%s\b' % var, body) or var in taken:
            n += 1
            var = f'{base}_ref{n}'
        taken.add(var)
        at = where[sorted(variables(expr))[0]]
        if any(j < at for j, k in uses):
            continue
        plan.append((at, T, expr, var, uses))
    return plan


def apply(text):
    out, last, count = [], 0, 0
    for name, static, params, body, start, end, m0 in functions(text):
        if body is None or not body.startswith('\n') or not text[end:end + 2].startswith('}\n'):
            continue
        plan = entry_plan(body, params) if ENTRY else plan_function(body, params)
        if not plan:
            continue
        edits = []
        for s, T, expr, var, uses in plan:
            for j, k in uses:
                edits.append((j, k, var))
            if ENTRY:
                s = s if s else len(body) - len(body.lstrip())
            ls = body.rfind('\n', 0, s) + 1
            ind = re.match(r'[ \t]*', body[ls:])[0]
            ins = s
            while ins < len(body):
                if body[ins] in ' \t\n':
                    ins += 1
                elif body.startswith('/*', ins):
                    ins = body.index('*/', ins) + 2
                elif body.startswith('//', ins):
                    ins = body.index('\n', ins)
                else:
                    break
            edits.append((ins, ins, f'{T} *{var} = GAME_REF({T}, {expr});\n{ind}'))
            count += 1
        new = body
        for a, b, rep in sorted(edits, key=lambda e: (e[0], e[1]), reverse=True):
            new = new[:a] + rep + new[b:]
        out.append(text[last:m0.end()])
        out.append(new)
        last = end
    out.append(text[last:])
    return ''.join(out), count


ENTRY = False        # --entry: hoist stack-frame parameter views to the top of the function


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
    if '--entry' in a:
        a.remove('--entry'); ENTRY = True
    if '--list' in a:
        a.remove('--list'); lst = True
    if '--files' in a:
        i = a.index('--files'); only = set(a[i + 1].split(',')); del a[i:i + 2]
    main(sys.argv[1], only, lst)
