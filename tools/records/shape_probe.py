#!/usr/bin/env python3
"""Which placeholder shapes are really ControlRecord views?

    shape_probe.py [--apply]

For every field a multi-field Shape_*_and_N_more_* placeholder is used through, find the
ControlRecord field at the same offset and width (a compiled probe measures offsets, sizes
and signedness on the real headers). Each use whose field has one is rewritten (the others stay shape uses):
    GAME_REF(Shape, A)->f     ->  GAME_REF(ControlRecord, A)->path
with a cast to the shape field's type where only the signedness differs and the use is a
read. Without --apply it prints the mapping."""
import collections
import os
import pathlib
import re
import subprocess
import sys

ROOT = pathlib.Path(__file__).resolve().parents[2]
SHAPE = r'Shape_\w+_and_\d+_more_[0-9a-f]+'
USE = re.compile(r'GAME_REF\((%s), ' % SHAPE)


def balanced(text, i):
    d = 1
    while d:
        c = text[i]
        d += (c == '(') - (c == ')')
        i += 1
    return i


def uses(text):
    """(start, end of the whole expression, shape, base expression, path) for GAME_REF(Shape, A)->path."""
    for m in USE.finditer(text):
        k = balanced(text, m.end())
        base = text[m.end():k - 1]
        pm = re.match(r'->([A-Za-z_]\w*(?:\.[A-Za-z_]\w*)*)', text[k:])
        if pm:
            yield m.start(), k + pm.end(), m[1], base, pm[1], k + pm.end()


def probe(shapes_paths, fields, tmp):
    lines = ['#include <stdio.h>', '#include "game/records.h"', '#include "game/shapes.h"', '#include "game/game_image.h"', 'int main(void){']
    for (s, p) in sorted(shapes_paths):
        lines.append(f'printf("S {s} {p} %zu %zu %d\\n", offsetof({s},{p}), sizeof((({s}*)0)->{p}), (int)(((__typeof__((({s}*)0)->{p}))-1)<0));')
    for n, p, off in fields:
        lines.append(f'printf("C {n} {p} {int(off, 16)} %zu %d\\n", sizeof(((ControlRecord*)0)->{p}), (int)(((__typeof__(((ControlRecord*)0)->{p}))-1)<0));')
    lines.append('return 0;}')
    (tmp / 'probe.c').write_text('\n'.join(lines))
    subprocess.check_call(['gcc', '-m32', '-std=gnu11', '-w', '-DFA18_NATIVE', f'-I{ROOT}/tools/equiv/shim', f'-I{ROOT}/src', str(tmp / 'probe.c'), '-o', str(tmp / 'probe')])
    return subprocess.check_output([str(tmp / 'probe')], text=True).splitlines()


def main(apply):
    tmp = pathlib.Path(os.environ.get('CLAUDE_JOB_DIR', '/tmp')) / 'tmp' / 'probe'
    tmp.mkdir(parents=True, exist_ok=True)
    files = {p: p.read_text() for p in sorted((ROOT / 'src').rglob('*.c'))}
    used = collections.defaultdict(set)
    for t in files.values():
        for s0, e0, shape, base, path, end in uses(t):
            used[shape].add(path)
    fields = re.findall(r'GAME_FIELD_AT\(ControlRecord, (\w+), ([\w.]+), (0x[0-9A-Fa-f]+)\)', (ROOT / 'src/game/records.h').read_text())
    out = probe({(s, p) for s, ps in used.items() for p in ps}, fields, tmp)
    sf = {}
    cf = collections.defaultdict(list)
    for line in out:
        w = line.split()
        if w[0] == 'S':
            sf[(w[1], w[2])] = (int(w[3]), int(w[4]), int(w[5]))
        else:
            cf[(int(w[3]), int(w[4]))].append((w[2], int(w[5])))
    mapping = {}
    for (s, p), (off, size, signed) in sf.items():
        c = cf.get((off, size))
        if c:
            same = [x for x in c if x[1] == signed]
            mapping[(s, p)] = (same[0][0] if same else c[0][0], bool(same), size, signed)
    for s, ps in sorted(used.items()):
        ok = sum((s, p) in mapping for p in ps)
        print(f'{s}: {ok}/{len(ps)} fields map', '' if ok == len(ps) else ' missing: ' + ', '.join(sorted(p for p in ps if (s, p) not in mapping)))
    if not apply:
        return
    for path, text in files.items():
        edits = []
        for s0, e0, shape, base, p, end in uses(text):
            if (shape, p) not in mapping:
                continue        # a field ControlRecord does not name; the shape use stays
            cr, same, size, signed = mapping[(shape, p)]
            if same:
                edits.append((s0, e0, f'GAME_REF(ControlRecord, {base})->{cr}'))
            else:
                if re.match(r'\s*(?:=(?!=)|[-+*/&|^]=|<<=|>>=|\+\+|--)', text[e0:e0 + 6]) or re.search(r'(?:\+\+|--)\s*$', text[max(0, s0 - 3):s0]):
                    continue        # a store cannot go through a cast
                ctype = f'{"u" if not signed else ""}int{size * 8}_t'
                edits.append((s0, e0, f'(({ctype})GAME_REF(ControlRecord, {base})->{cr})'))
        if edits:
            for a, b, rep in sorted(edits, reverse=True):
                text = text[:a] + rep + text[b:]
            path.write_text(text)
            print('rewrote', path.relative_to(ROOT), len(edits))


if __name__ == '__main__':
    main('--apply' in sys.argv)
