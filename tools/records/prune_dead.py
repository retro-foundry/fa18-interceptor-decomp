#!/usr/bin/env python3
"""Remove functions nothing uses.

    prune_dead.py LINK_LOG [--apply]

LINK_LOG is the log of a link with -ffunction-sections -Wl,--gc-sections
-Wl,--print-gc-sections (scripts/build_amiga_gcc.sh variant): the functions it removed are
unreachable from main in that build. A function is also a candidate when it is static and
never mentioned. A candidate is removed only when every mention of its name outside its own
definition and its prototypes lies inside another removed function, so a use under an
#ifdef the Amiga build skips, in tools/native or in tools/equiv keeps it. The set is the
largest one with that property. Definitions go with the comment directly above them, and so
do their prototypes."""
import collections
import pathlib
import re
import sys

sys.path.insert(0, str(pathlib.Path(__file__).parent))
from retype import functions  # noqa: E402

ROOT = pathlib.Path(__file__).resolve().parents[2]


def blank_comments(text):
    """text with comments and string literals replaced by spaces (same offsets)."""
    def sp(m):
        return re.sub(r'[^\n]', ' ', m[0])
    return re.sub(r'/\*.*?\*/|//[^\n]*|"(?:\\.|[^"\\\n])*"|\'(?:\\.|[^\'\\\n])\'', sp, text, flags=re.S)


def main(log, apply):
    removed = set(re.findall(r"removing unused section '\.text\.(\w+)'", open(log).read()))
    files = {}
    for p in sorted(list((ROOT / 'src').rglob('*.[ch]')) + list((ROOT / 'tools/native').rglob('*.[ch]')) + list((ROOT / 'tools/equiv').rglob('*.[ch]'))):
        files[p] = p.read_text()
    clean = {p: blank_comments(t) for p, t in files.items()}
    defs = {}                                   # name -> [(path, start, end)]
    for p in files:
        if p.suffix != '.c' or ROOT / 'src' not in p.parents:
            continue
        for name, static, params, body, start, end, m in functions(files[p]):
            if body is None or name in ('main',):
                continue
            defs.setdefault(name, []).append((p, start, end + 1, static))
    # every mention of a function name, one pass per file; a mention is a prototype when its statement
    # starts with a type (so `void f(int);` is, `f(1);` and `return f(1);` are not)
    mentions = collections.defaultdict(list)
    proto = collections.defaultdict(list)
    names = set(defs)
    KW = {'return', 'else', 'do', 'case', 'goto', 'if', 'while', 'for', 'switch', 'sizeof'}
    ident = re.compile(r'[A-Za-z_]\w*')
    for p, t in clean.items():
        for m in ident.finditer(t):
            n = m[0]
            if n not in names:
                continue
            mentions[n].append((p, m.start()))
            s = m.start()
            while s > 0 and t[s - 1] not in ';{}':
                s -= 1
            pre = list(re.finditer(r'(?m)^[ \t]*#(?:[^\n]*\\\n)*[^\n]*$', t[s:m.start()]))
            if pre:
                s += pre[-1].end()
            head = t[s:m.start()]
            words = re.findall(r'[A-Za-z_]\w*', head)
            if not words or words[0] in KW or re.search(r'[=(),+\-<>&|!?:]', head.replace('(*', '')) or not re.match(r'\s*\(', t[m.end():m.end() + 8]):
                continue
            q, d = m.end(), 0
            while q < len(t):
                c = t[q]
                d += (c == '(') - (c == ')')
                if d == 0 and c in ';{':
                    break
                q += 1
            if q < len(t) and t[q] == ';':
                proto[n].append((p, s + len(head) - len(head.lstrip()), q + 1, None))
    for n in names:
        proto.setdefault(n, [])
    def in_span(path, pos, spans):
        return any(path == sp and s <= pos < e for sp, s, e, _ in spans)
    # names that build files, scripts, the web shell and tests mention (exported symbols, ctest targets...)
    external = set()
    for q in ROOT.rglob('*'):
        if not q.is_file() or q.suffix in ('.o', '.exe', '.png', '.zip', '.bin', '.adf') or 'build' in q.relative_to(ROOT).parts[:1] or q.is_symlink():
            continue
        rel = q.relative_to(ROOT).as_posix()
        if rel.startswith(('src/', 'tools/records/rules/', '.git/', 'result')) or (rel.startswith('tools/native/') and q.suffix in ('.c', '.h')) or (rel.startswith('tools/equiv/') and q.suffix in ('.c', '.h')):
            continue
        try:
            external |= names & set(re.findall(r'[A-Za-z_]\w*', q.read_text()))
        except (UnicodeDecodeError, OSError):
            pass
    print(len(external), 'function names are mentioned outside src and the C tools')
    cand = {n for n in names if n in removed and n not in external}
    cand |= {n for n in names if n not in external and all(d[3] for d in defs[n]) and not [x for x in mentions[n] if not in_span(*x, defs[n]) and not in_span(*x, proto[n])]}
    changed = True
    while changed:
        changed = False
        spans = [(p, s, e) for n in cand for (p, s, e, _) in defs[n]]
        for n in sorted(cand):
            live = [x for x in mentions[n] if not in_span(*x, defs[n]) and not in_span(*x, proto[n])
                    and not any(x[0] == p and s <= x[1] < e for p, s, e in spans)]
            if live:
                cand.discard(n)
                changed = True
    print(len(cand), 'removable functions')
    per = collections.Counter(d[0] for n in cand for d in defs[n])
    for p, c in per.most_common():
        print(f'  {p.relative_to(ROOT)}: {c}')
    if not apply:
        return
    edits = collections.defaultdict(list)
    for n in cand:
        for (p, s, e, _) in defs[n]:
            edits[p].append((s, e))
        for (p, s, e, _) in proto[n]:
            edits[p].append((s, e))
    for p, es in edits.items():
        t = files[p]
        is_def = {(s, e) for n in cand for (q, s, e, _) in defs[n] if q == p}
        for s, e in sorted(set(es), reverse=True):
            definition = (s, e) in is_def
            m = re.match(r'[ \t]*(?:/\*(?:(?!\*/).)*\*/|//[^\n]*)?[ \t]*(?:\n|\Z)', t[e:], re.S)
            if m:
                e += m.end()                        # the rest of its line, trailing comment included
            nxt = t[e:e + 80].lstrip(' \t')
            alone = definition or nxt[:1] in ('\n', '', '#') or nxt.startswith(('/*', '//'))
            if alone:
                c = re.search(r'(?:/\*(?:(?!\*/).)*\*/[ \t]*\n|(?://[^\n]*\n))+\Z', t[:s], re.S)
                if c and not t[:s][c.start():].lstrip().startswith('#'):
                    s = c.start()
            t = t[:s] + t[e:]
        p.write_text(re.sub(r'\n{3,}', '\n\n', t))


if __name__ == '__main__':
    main(sys.argv[1], '--apply' in sys.argv)
