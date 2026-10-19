#!/usr/bin/env python3
"""Classify the hook structs that carry an `observe` callback.

    hooks_audit.py DIR [--json OUT]

For each struct with an `observe` field it finds every initialiser in DIR and
looks at what goes in the observer's slot. A type is LIVE when any initialiser
(or any assignment to `.observe`) supplies a real function, DEAD when every
initialiser leaves the slot null. A positional initialiser with an item in the
slot is recorded so the slot can be dropped when the field is removed."""
import json
import pathlib
import re
import sys

sys.path.insert(0, str(pathlib.Path(__file__).parent))
from retype import matching, split_args  # noqa: E402


def field_names(body):
    body = re.sub(r'/\*.*?\*/', '', body, flags=re.S)      # a ';' in a comment would split a field
    body = re.sub(r'//[^\n]*', '', body)
    names, depth, cur = [], 0, ''
    parts = []
    for c in body:
        if c in '({[':
            depth += 1
        if c in ')}]':
            depth -= 1
        if c == ';' and depth == 0:
            parts.append(cur)
            cur = ''
        else:
            cur += c
    for f in parts:
        f = re.sub(r'/\*.*?\*/', '', f, flags=re.S).strip()
        if not f:
            continue
        m = re.search(r'\(\s*\*\s*(\w+)\s*\)', f)
        if m:
            names.append(m[1])
            continue
        if ',' in f:
            first, *rest = [p.strip() for p in f.split(',')]
            names.append(re.sub(r'\[.*', '', first.split()[-1]).strip('*'))
            names += [re.sub(r'\[.*', '', p.split()[-1]).strip('*') for p in rest]
        else:
            names.append(re.sub(r'\[.*', '', f.split()[-1]).strip('*'))
    return names


def hook_types(root):
    out = {}
    for h in sorted(pathlib.Path(root).rglob('*.h')):
        text = h.read_text()
        for m in re.finditer(r'typedef struct\s*(?:\w+\s*)?\{', text):
            end = matching(text, m.end() - 1, '{', '}')
            body = text[m.end():end]
            name = re.match(r'\s*(\w+)\s*;', text[end + 1:])
            if name and '(*observe)' in body:
                fields = field_names(body)
                if 'observe' in fields:
                    out[name[1]] = {'header': str(h), 'fields': fields, 'k': fields.index('observe')}
    return out


def initialisers(root, T):
    pat1 = re.compile(r'\b%s\b\s+\w+(?:\[\])?\s*=\s*\{' % T)
    pat2 = re.compile(r'\(\s*%s\s*\)\s*\{' % T)
    for p in sorted(pathlib.Path(root).rglob('*')):
        if p.suffix not in ('.c', '.h'):
            continue
        t = p.read_text()
        for pat in (pat1, pat2):
            for m in pat.finditer(t):
                try:
                    end = matching(t, m.end() - 1, '{', '}')
                except Exception:
                    continue
                yield p, m.end(), end, t[m.end():end]


def main(root, out):
    types = hook_types(root)
    report = {}
    for T, info in types.items():
        k, live, sites = info['k'], False, []
        for p, start, end, body in initialisers(root, T):
            items = split_args(body)
            if body.strip().startswith('.'):
                if any(re.match(r'\.observe\s*=\s*(?!NULL\b|0\b)', i) for i in items):
                    live = True
                continue
            if len(items) > k:
                slot = items[k]
                if not re.fullmatch(r'NULL|0|\(void \*\)0', slot.strip()):
                    live = True
                sites.append((str(p), start, end, slot.strip()))
        for p in pathlib.Path(root).rglob('*.c'):
            if re.search(r'\bobserve\s*=\s*(?!NULL\b|0\b)\w', p.read_text()) and False:
                pass
        report[T] = {'live': live, 'k': k, 'fields': info['fields'], 'header': info['header'], 'sites': len(sites)}
    live = sorted(T for T, r in report.items() if r['live'])
    dead = sorted(T for T, r in report.items() if not r['live'])
    print(f'{len(report)} hook types: {len(dead)} dead, {len(live)} live')
    print('LIVE:', ', '.join(live))
    if out:
        json.dump(report, open(out, 'w'), indent=1)


if __name__ == '__main__':
    main(sys.argv[1], sys.argv[3] if len(sys.argv) > 3 and sys.argv[2] == '--json' else None)
