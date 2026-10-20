#!/usr/bin/env python3
"""Retype `gaddr` handles used as a record of one type to `T *`.

    retype_typed.py DIR [--files REL.c,...] [--list] [TYPE...]

--locals-only skips parameters. --shapes also retypes handles used as one of the generated Shape_* placeholders. --files limits the functions retyped to those defined in the named files (relative to DIR;
their callers anywhere are still updated); --list prints the candidates per file and changes
nothing. The word-stream type GameWord is never used as a handle type.

A function parameter or single-declarator local `gaddr x` qualifies when every
GAME_REF(T, x) in the function names the same T (not a Shape_* placeholder; if
TYPE arguments are given, one of them) and x is never advanced by arithmetic or
address-taking. Then
  - the declaration becomes `T *x` (a local's initialiser and assignments are
    wrapped in GAME_PTR(T, ...));
  - GAME_REF(T, x) becomes x and any other use of x GAME_ADDR_OF(x);
  - every call of a retyped function wraps that argument in GAME_PTR(T, ...);
and GAME_PTR(T, GAME_ADDR_OF(y)) collapses to y. Functions are keyed by name for
non-static ones (so prototypes follow) and by file for static ones."""
import pathlib
import re
import sys

sys.path.insert(0, str(pathlib.Path(__file__).parent))
from structify import skip, split_call  # noqa: E402
from retype import idents, matching, split_args, functions  # noqa: E402


# Files whose accesses go through local macros the rewrite cannot see.
EXCLUDE = {'render/draw_stream.c'}
CONV = 'GAME_PTR'      # --ref: GAME_REF, which keeps the original's behaviour for address 0 and adds no null test
CONTROL = False       # --control: ControlRecord handles too
LOCALS_ONLY = False   # --locals-only: leave parameters (and so every call) alone
SHAPES = False   # --shapes: placeholder Shape_* types count as handle types too


def uses_of(body, nm):
    return re.findall(r'GAME_REF\(\s*(\w+)\s*,\s*%s\s*\)' % nm, body)


def modified(body, nm):
    return re.search(rf'(?<![\w.>]){nm}\s*(?:[-+*/&|^]=(?!=)|<<=|>>=|\+\+|--)|(?:\+\+|--)\s*{nm}\b|&\s*{nm}\b', body)


def pick_type(body, nm, allowed):
    ts = set(uses_of(body, nm))
    if len(ts) != 1:
        return None
    t = ts.pop()
    if (t.startswith('Shape_') and not SHAPES) or t in (() if CONTROL else ('ControlRecord',)) + ('GameWord',) or (allowed and t not in allowed):
        return None
    return t


def fix_body(body, decls):
    """decls: name -> type. Rewrites uses, assignments and local declarations."""
    holders = {}
    for nm, T in decls.items():
        def decl(m, nm=nm, T=T):
            token = f'@@D{len(holders)}@@'
            holders[token] = nm
            const = m[2] is not None
            init = f' = {CONV}({T}, {m[3]})' if m[3] else ''
            return f'{m[1]}{T} *{"const " if const else ""}{token}{init};'
        body = re.sub(r'^([ \t]*)(const\s+)?gaddr\s+%s\s*(?:=\s*([^;]*?))?\s*;' % nm, decl, body, flags=re.M)

        def assign(m, nm=nm, T=T):
            token = f'@@D{len(holders)}@@'
            holders[token] = nm
            return f'{token} = {CONV}({T}, {m[1].strip()});'
        body = re.sub(rf'(?<![\w.>@]){nm}\s*=(?!=)\s*([^;{{}}]*?);', assign, body)
        body = re.sub(r'GAME_REF\(\s*%s\s*,\s*%s\s*\)' % (T, nm), '\x01' + nm + '\x01', body)
    out, last = [], 0
    for s, e, name in list(idents(body)):
        if name in decls and s >= last:
            before = body[:s].rstrip()
            if before.endswith('.') or before.endswith('->') or body[s - 1:s] == '\x01':
                continue
            out.append(body[last:s])
            out.append(f'GAME_ADDR_OF({name})')
            last = e
    out.append(body[last:])
    body = ''.join(out).replace('\x01', '')
    for token, nm in holders.items():
        body = body.replace(token, nm)
    return body


SPLIT = re.compile(r'^([ \t]*)((?:const\s+)?)gaddr\s+(\w+(?:\s*,\s*\w+)+)\s*;', re.M)


def split_multi(body):
    """`gaddr a, b;` -> one declaration per name, so each can be retyped on its own."""
    return SPLIT.sub(lambda m: '\n'.join(f'{m[1]}{m[2]}gaddr {n.strip()};' for n in m[3].split(',')), body)


def main(root, allowed, only_files=None, list_only=False):
    files = [p for p in sorted(pathlib.Path(root).rglob('*'))
             if p.suffix in ('.c', '.h') and p.relative_to(root).as_posix() not in EXCLUDE]
    plan = {}          # (scope, func) -> {position: type}
    locals_plan = {}   # (path, func, start) -> {name: type}
    for path in files:
        if path.suffix != '.c':
            continue
        if only_files is not None and path.relative_to(root).as_posix() not in only_files:
            continue
        text = path.read_text()
        for name, static, params, body, start, end, m in functions(text):
            if body is None:
                continue
            for i, prm in enumerate(params):
                mm = re.fullmatch(r'gaddr\s+(\w+)', prm)
                if mm and not LOCALS_ONLY and not modified(body, mm[1]):
                    T = pick_type(body, mm[1], allowed)
                    if T:
                        plan.setdefault((str(path) if static else None, name), {})[i] = T
            names, multi = set(), set()
            body = split_multi(body)
            for mm in re.finditer(r'^[ \t]*(?:const\s+)?gaddr\s+([^;]*);', body, re.M):
                declarators = split_args(mm[1])
                for d in declarators:
                    nm = re.match(r'(\w+)', d)
                    if nm:
                        (names if len(declarators) == 1 else multi).add(nm[1])
            for nm in names - multi:
                if any(re.search(rf'\b{nm}\b', prm) for prm in params) or modified(body, nm):
                    continue
                T = pick_type(body, nm, allowed)
                if T:
                    locals_plan.setdefault((str(path), name), {})[nm] = T
    print(len(plan), 'functions with handle parameters,', sum(len(v) for v in locals_plan.values()), 'locals')
    if list_only:
        per = {}
        for (scope, name), v in plan.items():
            per.setdefault(scope or '(exported)', []).append(name)
        for (path, name), v in locals_plan.items():
            per.setdefault(path, []).append(name + ':locals')
        for k in sorted(per):
            print(k, len(per[k]))
        return
    for path in files:
        text = path.read_text()
        orig = text
        out, last = [], 0
        for name, static, params, body, start, end, m in functions(text):
            key = (str(path) if static else None, name)
            ps = plan.get(key) or plan.get((None, name))
            ls = locals_plan.get((str(path), name), {}) if body is not None else {}
            if not ps and not ls:
                continue
            if body is not None and ls:
                body = split_multi(body)
            new, decls = list(params), dict(ls)
            for i, T in (ps or {}).items():
                mm = re.fullmatch(r'gaddr\s+(\w+)', params[i]) if i < len(params) else None
                if mm:
                    new[i] = f'{T} *{mm[1]}'
                    decls[mm[1]] = T
            out.append(text[last:start])
            out.append(f'{m[1]}{name}({", ".join(new)}){m[4]}')
            if body is not None:
                out.append(fix_body(body, decls))
                last = end
            else:
                last = m.end()
        out.append(text[last:])
        text = ''.join(out)
        # call sites (arguments are rewritten first, so nested calls are found)
        def wrap_calls(text):
            out, last = [], 0
            for s, e, name in list(idents(text)):
                if s < last:
                    continue
                key = (str(path), name) if (str(path), name) in plan else (None, name)
                if key not in plan:
                    continue
                k = e
                while k < len(text) and text[k] in ' \t':
                    k += 1
                if k >= len(text) or text[k] != '(':
                    continue
                ls = text.rfind('\n', 0, s) + 1
                prefix = text[ls:s]
                if prefix.strip() and re.fullmatch(r'(?:static\s+)?[A-Za-z_][\w \t\*]*?[ \t\*]', prefix):
                    continue
                args, after = split_call(text, k)
                args = [wrap_calls(a) for a in args]
                args = [f'{CONV}({plan[key][i]}, {a})' if i in plan[key] and not a.startswith(('GAME_PTR(', 'GAME_REF(')) else a
                        for i, a in enumerate(args)]
                out.append(text[last:k] + '(' + ', '.join(args) + ')')
                last = after
            out.append(text[last:])
            return ''.join(out)
        text = wrap_calls(text)
        text = re.sub(r'GAME_PTR\(\s*\w+\s*,\s*GAME_ADDR_OF\(([^()]*)\)\)', r'\1', text)
        text = re.sub(r'GAME_ADDR_OF\(GAME_PTR\(\s*\w+\s*,\s*([^()]*)\)\)', r'\1', text)
        if text != orig:
            if path.suffix == '.c' and '"game/game_image.h"' not in text:
                lines = text.split('\n')
                first = min(i for i, l in enumerate(lines) if l.startswith('#include'))
                lines.insert(first + 1, '#include "game/game_image.h"')
                text = '\n'.join(lines)
            path.write_text(text)


if __name__ == '__main__':
    args = sys.argv[2:]
    only, lst = None, False
    if '--control' in args:
        args.remove('--control'); CONTROL = True
    if '--ref' in args:
        args.remove('--ref'); CONV = 'GAME_REF'
    if '--locals-only' in args:
        args.remove('--locals-only'); LOCALS_ONLY = True
    if '--shapes' in args:
        args.remove('--shapes'); SHAPES = True
    if '--list' in args:
        args.remove('--list'); lst = True
    if '--files' in args:
        i = args.index('--files'); only = set(args[i + 1].split(',')); del args[i:i + 2]
    main(sys.argv[1], set(args), only, lst)
