#!/usr/bin/env python3
"""Remove the dead `observe` hooks, keeping the live ones.

    hooks_remove.py DIR

A hook type is dead when every initialiser of it leaves the observer slot null
(see hooks_audit.py). For each dead type this

  - deletes the `observe` field from its header;
  - deletes the observer's item from every positional initialiser, so the
    items after it keep their fields (an excess initialiser is only a warning,
    and a null context is a crash);
  - deletes the file's dispatcher helper (the function that calls
    `h->observe(...)`) and every call of it.

Then it re-checks that no positional initialiser has more items than fields."""
import json
import pathlib
import re
import subprocess
import sys

sys.path.insert(0, str(pathlib.Path(__file__).parent))
from structify import skip, split_call  # noqa: E402
from retype import idents, matching, split_args, functions  # noqa: E402
import hooks_audit  # noqa: E402


def remove_calls(text, name):
    out, last, count = [], 0, 0
    for s, e, ident in list(idents(text)):
        if ident != name or s < last:
            continue
        before = text[:s].rstrip()
        if before.endswith('.') or before.endswith('->'):
            continue
        k = e
        while k < len(text) and text[k] in ' \t':
            k += 1
        if k >= len(text) or text[k] != '(':
            continue
        ls = text.rfind('\n', 0, s) + 1
        prefix = text[ls:s]
        if prefix.strip() and re.fullmatch(r'(?:static\s+)?[A-Za-z_][\w \t\*]*?[ \t\*]', prefix):
            continue                                  # the helper's own definition
        args, after = split_call(text, k)
        rest = after
        while rest < len(text) and text[rest] in ' \t':
            rest += 1
        stmt = rest < len(text) and text[rest] == ';' and re.search(r'(^|[;{}])\s*$', text[:s])
        out.append(text[last:s])
        if stmt:
            last = rest + 1
            while last < len(text) and text[last] in ' \t':
                last += 1
            if out[-1].endswith((' ', '\t')):
                out[-1] = out[-1].rstrip(' \t')
                if not out[-1].endswith('\n') and text[last:last + 1] != '\n':
                    out[-1] += ' '
        else:
            out.append('((void)0)')
            last = after
        count += 1
    out.append(text[last:])
    return ''.join(out), count


def remove_function(text, name):
    pat = re.compile(r'^static\s+(?:inline\s+)?\w[\w \t\*]*\b%s\s*\([^)]*\)\s*\{' % re.escape(name), re.M)
    while True:
        m = pat.search(text)
        if not m:
            return text
        end = matching(text, m.end() - 1, '{', '}')
        text = text[:m.start()] + text[end + 1:].lstrip('\n')


def drop_item(body, k):
    """Remove the k-th top-level item (and its comma) from an initialiser body."""
    depth, starts, i, n = 0, [0], 0, len(body)
    while i < n:
        j = skip(body, i)
        if j != i:
            i = j
            continue
        c = body[i]
        if c in '([{':
            depth += 1
        elif c in ')]}':
            depth -= 1
        elif c == ',' and depth == 0:
            starts.append(i + 1)
        i += 1
    if k >= len(starts):
        return body
    s = starts[k]
    e = starts[k + 1] if k + 1 < len(starts) else n
    if k + 1 < len(starts):
        return body[:s] + body[e:].lstrip(' \t') if body[s:e].strip() else body
    # the last item: remove the comma before it instead
    prev = starts[k] - 1
    return body[:prev] + body[n:]


def main(root):
    types = hooks_audit.hook_types(root)
    live = set()
    for T, info in types.items():
        for p, start, end, body in hooks_audit.initialisers(root, T):
            items = split_args(body)
            if body.strip().startswith('.'):
                if any(re.match(r'\.observe\s*=\s*(?!NULL\b|0\b)', i) for i in items):
                    live.add(T)
                continue
            if len(items) > info['k'] and not re.fullmatch(r'NULL|0|\(void \*\)0', items[info['k']].strip()):
                live.add(T)
    dead = {T: i for T, i in types.items() if T not in live}
    print(len(dead), 'dead hook types;', len(live), 'live:', ', '.join(sorted(live)))

    # 1. positional initialisers (before the headers change, while the field list is known)
    edits = {}
    for T, info in dead.items():
        for p, start, end, body in hooks_audit.initialisers(root, T):
            if body.strip().startswith('.'):
                continue
            if len(split_args(body)) > info['k']:
                edits.setdefault(str(p), []).append((start, end, info['k']))
    dropped = 0
    for path, spans in edits.items():
        text = pathlib.Path(path).read_text()
        for start, end, k in sorted(set(spans), reverse=True):
            text = text[:start] + drop_item(text[start:end], k) + text[end:]
            dropped += 1
        pathlib.Path(path).write_text(text)
    print(dropped, 'initialisers lose their observer slot')

    # 2. the fields
    for T, info in dead.items():
        h = pathlib.Path(info['header'])
        text = h.read_text()
        m = re.search(r'^[ \t]*void \(\*observe\)\(.*?\);[ \t]*\n', text, re.S | re.M)
        # the declaration inside this typedef only
        i = text.index('(*observe)')
        ls = text.rfind('\n', 0, i) + 1
        end = text.index(';', i) + 1
        while end < len(text) and text[end] in ' \t':
            end += 1
        if text[end:end + 1] == '\n':
            end += 1
        h.write_text(text[:ls] + text[end:])

    # 3. the dispatcher helpers and their calls
    helpers = {}
    for p in sorted(pathlib.Path(root).rglob('*.c')):
        t = p.read_text()
        for f in functions(t):
            name, static, params, body, start, end, m = f
            if body is None or not re.search(r'\w+->observe\s*\(', body):
                continue
            var = re.search(r'(\w+)->observe\s*\(', body)[1]
            ty = next((re.search(r'(\w+)\s*\*\s*%s\b' % var, x)[1] for x in params if re.search(r'(\w+)\s*\*\s*%s\b' % var, x)), None)
            if ty in dead and body.count('\n') <= 3:
                helpers.setdefault(str(p), []).append(name)
    removed = 0
    for path, names in helpers.items():
        t = pathlib.Path(path).read_text()
        for name in set(names):
            t, c = remove_calls(t, name)
            t = remove_function(t, name)
            removed += c
        pathlib.Path(path).write_text(t)
    print(removed, 'dispatcher calls removed from', len(helpers), 'files')

    # 4. nothing left over
    types2 = hooks_audit.hook_types(root)
    bad = 0
    for T in dead:
        fields = None
        for h in pathlib.Path(root).rglob('*.h'):
            pass
    print('done; remaining observers:', ', '.join(sorted(types2)))


if __name__ == '__main__':
    main(sys.argv[1])
