#!/usr/bin/env python3
"""Retype `gaddr` control-record handle parameters to `ControlRecord *`.

    retype.py CONFIG.json DIR...

CONFIG maps a function name to the parameter names to retype. For each such
function the script
  - changes `gaddr NAME` to `ControlRecord *NAME` in its prototype and definition;
  - in its body turns CONTROL_RECORD(NAME) into NAME and any other use of NAME
    into CONTROL_ADDR(NAME), so address arithmetic keeps its meaning;
  - wraps the matching argument of every call in CONTROL_RECORD(...), the game
    address -> pointer conversion, in all files under DIR.
A CONTROL_RECORD(CONTROL_ADDR(x)) pair then collapses to x. Calls that pass a
handle already converted come out right; the rest are fixed by the compiler."""
import json
import pathlib
import re
import sys

sys.path.insert(0, str(pathlib.Path(__file__).parent))
from structify import skip, split_call  # noqa: E402

IDENT = re.compile(r'[A-Za-z_]\w*')


def idents(text):
    """(start, end, name) of identifiers outside comments and strings."""
    i, n = 0, len(text)
    while i < n:
        j = skip(text, i)
        if j != i:
            i = j
            continue
        m = IDENT.match(text, i)
        if m:
            yield m.start(), m.end(), m[0]
            i = m.end()
        else:
            i += 1


def matching(text, i, open_c, close_c):
    depth = 0
    j = i
    while True:
        k = skip(text, j)
        if k != j:
            j = k
            continue
        if text[j] == open_c:
            depth += 1
        elif text[j] == close_c:
            depth -= 1
            if depth == 0:
                return j
        j += 1


def retype_params(params, positions):
    """New parameter list, and the names of the parameters retyped."""
    parts, names = split_args(params), []
    for i in positions:
        m = re.fullmatch(r'gaddr\s+(\w+)', parts[i]) if i < len(parts) else None
        if m:
            names.append(m[1])
            parts[i] = f'ControlRecord *{m[1]}'
    return ', '.join(parts), names


def split_args(s):
    parts, depth, cur = [], 0, ''
    for c in s:
        if c in '([{':
            depth += 1
        elif c in ')]}':
            depth -= 1
        if c == ',' and depth == 0:
            parts.append(cur.strip())
            cur = ''
        else:
            cur += c
    if cur.strip():
        parts.append(cur.strip())
    return parts


def fix_body(body, names):
    out, last = [], 0
    toks = list(idents(body))
    for k, (s, e, name) in enumerate(toks):
        if name not in names:
            continue
        before = body[:s].rstrip()
        if before.endswith('.') or before.endswith('->'):
            continue
        out.append(body[last:s])
        last = e
        out.append(f'\0{name}\0')
    out.append(body[last:])
    t = ''.join(out)
    # CONTROL_RECORD(\0x\0) -> x ; others -> CONTROL_ADDR(x)
    t = re.sub(r'CONTROL_RECORD\(\s*\0(\w+)\0\s*\)', r'\1', t)
    t = re.sub(r'\0(\w+)\0', r'CONTROL_ADDR(\1)', t)
    return t


SIG = re.compile(r'^((?:static\s+)?[A-Za-z_][\w \t\*]*?[ \t\*])(\w+)\(([^)]*)\)(\s*[;{])', re.M)
NOT_FUNCTIONS = {'if', 'while', 'for', 'switch', 'return', 'sizeof'}


def functions(text):
    """(name, is_static, params, body or None, start, end) of each declaration."""
    for m in SIG.finditer(text):
        if m[2] in NOT_FUNCTIONS or m[1].lstrip().startswith(('return', 'else', 'typedef')):
            continue
        body = None
        end = m.end()
        if m[4].strip() == '{':
            try:
                end = matching(text, m.end() - 1, '{', '}')
            except IndexError:      # a macro body or other brace we cannot match
                continue
            body = text[m.end():end]
        yield m[2], m[1].lstrip().startswith('static'), split_args(m[3]), body, m.start(), end, m


def candidates(root):
    """Functions that take a `gaddr` handle only to read it as a control record."""
    found = {}
    for path in sorted(pathlib.Path(root).rglob('*.c')):
        text = path.read_text()
        for name, static, params, body, start, end, m in functions(text):
            if body is None:
                continue
            pos = []
            for i, prm in enumerate(params):
                mm = re.fullmatch(r'gaddr\s+(\w+)', prm)
                if not mm:
                    continue
                nm = mm[1]
                uses = re.findall(rf'CONTROL_RECORD\(\s*{nm}\s*\)', body)
                assigned = re.search(rf'(?<![\w.>])(?:{nm}\s*(?:[-+*/&|^]?=(?!=)|\+\+|--)|(?:\+\+|--)\s*{nm}\b|&\s*{nm}\b)', body)
                if uses and not assigned:
                    pos.append(i)
            if pos:
                found[(str(path), name)] = (static, pos)
    return found


def apply_entry(files, entry):
    name, positions, only = entry['func'], entry['positions'], entry.get('file')
    for path in files:
        if only and str(path) != only:
            continue
        text = path.read_text()
        out, last = [], 0
        for fname, static, params, body, start, end, m in functions(text):
            if fname != name:
                continue
            new, names = list(params), []
            for i in positions:
                mm = re.fullmatch(r'gaddr\s+(\w+)', params[i]) if i < len(params) else None
                if mm:
                    names.append(mm[1])
                    new[i] = f'ControlRecord *{mm[1]}'
            out.append(text[last:start])
            out.append(f'{m[1]}{name}({", ".join(new)}){m[4]}')
            if body is not None:
                out.append(fix_body(body, set(names)))
                last = end
            else:
                last = m.end()
        out.append(text[last:])
        text = ''.join(out)
        # call sites
        out, last = [], 0
        sig_lines = set()
        for s_, e_, nm in idents(text):
            if nm != name or s_ < last:
                continue
            k = e_
            while k < len(text) and text[k] in ' \t':
                k += 1
            if k >= len(text) or text[k] != '(':
                continue
            ls = text.rfind('\n', 0, s_) + 1
            prefix = text[ls:s_]
            if prefix.strip() and re.fullmatch(r'(?:static\s+)?[A-Za-z_][\w \t\*]*?[ \t\*]', prefix):
                continue
            args, after = split_call(text, k)
            args = [f'CONTROL_RECORD({a})' if i in positions and not a.startswith('CONTROL_RECORD(') else a
                    for i, a in enumerate(args)]
            out.append(text[last:k] + '(' + ', '.join(args) + ')')
            last = after
        out.append(text[last:])
        text = ''.join(out)
        text = re.sub(r'CONTROL_RECORD\(CONTROL_ADDR\(([^()]*)\)\)', r'\1', text)
        text = re.sub(r'CONTROL_ADDR\(CONTROL_RECORD\(([^()]*)\)\)', r'\1', text)
        path.write_text(text)


def add_type_includes(files):
    """A header that now names ControlRecord must include its definition."""
    for path in files:
        if path.suffix != '.h' or path.name in ('records.h', 'game_image.h'):
            continue
        text = path.read_text()
        if 'ControlRecord' in text and '"game/records.h"' not in text:
            m = re.search(r'^#define \w+\n', text, re.M)
            if m:
                text = text[:m.end()] + '#include "game/records.h"\n' + text[m.end():]
                path.write_text(text)


DECL = r'^([ \t]*)(const\s+)?gaddr\s+%s\s*(?:=\s*([^;]*?))?\s*;'


def local_names(params, body):
    """Locals declared on their own line as `gaddr NAME`, used as control-record
    handles and never moved by arithmetic, address-taking or a comma declaration."""
    names = set()
    for m in re.finditer(r'^[ \t]*(?:const\s+)?gaddr\s+(\w+)\s*(?:=[^;]*)?;', body, re.M):
        names.add(m[1])
    ok = set()
    for nm in names:
        if any(re.search(rf'\b{nm}\b', prm) for prm in params):
            continue
        if not re.search(rf'CONTROL_RECORD\(\s*{nm}\s*\)', body):
            continue
        if re.search(rf'gaddr[^;(]*,\s*{nm}\b|gaddr\s+\w+\s*,[^;(]*\b{nm}\b', body):
            continue
        if re.search(rf'(?<![\w.>]){nm}\s*(?:[-+*/&|^]=(?!=)|<<=|>>=|\+\+|--)|(?:\+\+|--)\s*{nm}\b|&\s*{nm}\b', body):
            continue
        ok.add(nm)
    return ok


def fix_locals(body, names):
    holders = {}
    for nm in sorted(names):
        def decl(m, nm=nm):
            token = f'@@D{len(holders)}@@'
            holders[token] = nm
            const = ' const' if m[2] else ''
            init = f' = CONTROL_RECORD({m[3]})' if m[3] else ''
            return f'{m[1]}ControlRecord *{const.strip()}{" " if const else ""}{token}{init};'
        body = re.sub(DECL % nm, decl, body, flags=re.M)
        def assign(m, nm=nm):
            token = f'@@D{len(holders)}@@'
            holders[token] = nm
            return f'{token} = CONTROL_RECORD({m[1].strip()});'
        body = re.sub(rf'(?<![\w.>@]){nm}\s*=(?!=)\s*([^;{{}}]*?);', assign, body)
    body = fix_body(body, set(names))
    for token, nm in holders.items():
        body = body.replace(token, nm)
    return body


def convert_locals(root):
    changed = 0
    for path in sorted(pathlib.Path(root).rglob('*.c')):
        text = path.read_text()
        out, last = [], 0
        for name, static, params, body, start, end, m in functions(text):
            if body is None:
                continue
            names = local_names(params, body)
            if not names:
                continue
            out.append(text[last:m.end()])
            out.append(fix_locals(body, names))
            last = end
            changed += len(names)
        out.append(text[last:])
        new = ''.join(out)
        new = re.sub(r'CONTROL_RECORD\(CONTROL_ADDR\(([^()]*)\)\)', r'\1', new)
        new = re.sub(r'CONTROL_ADDR\(CONTROL_RECORD\(([^()]*)\)\)', r'\1', new)
        if new != text:
            path.write_text(new)
    print(changed, 'locals')


def main(mode, root):
    files = [p for p in sorted(pathlib.Path(root).rglob('*')) if p.suffix in ('.c', '.h')]
    if mode == 'locals':
        convert_locals(root)
    elif mode == 'auto':
        entries = []
        for (path, name), (static, pos) in candidates(root).items():
            entries.append({'func': name, 'positions': pos, 'file': path if static else None})
        print(len(entries), 'functions')
        for e in entries:
            apply_entry(files, e)
    else:
        for e in json.load(open(mode)):
            apply_entry(files, e)
    add_type_includes(files)


if __name__ == '__main__':
    main(sys.argv[1], sys.argv[2])
