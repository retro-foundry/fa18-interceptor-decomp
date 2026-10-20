#!/usr/bin/env python3
"""Which placeholder shapes are really a named record?

    shape_probe.py [--apply] [--min-fields N] [RECORD...]

For every field a Shape_* placeholder is used through, find the field of a named record at
the same offset and width (a compiled probe measures offsets, sizes and signedness on the
real headers). A shape is a view of RECORD when every field used has one; with no RECORD
given, every record type that has GAME_FIELD_AT entries is tried and a shape needs exactly
one fit and at least --min-fields (default 3) distinct offsets, the farthest at +0x20 or more, so a handful of
fields near the start never pass for a record. Name RECORD explicitly for dense word/long arrays (Matrix3, Point3...),
which fit almost any set of fields by coincidence. --apply rewrites each use of such a shape:
    GAME_REF(Shape, A)->f     ->  GAME_REF(RECORD, A)->path
with a cast to the shape field's type where only the signedness differs and the use is a
read (a store cannot go through a cast; that use stays). The rewrite is address-neutral:
same base, same offset, same width."""
import collections
import os
import pathlib
import re
import subprocess
import sys

ROOT = pathlib.Path(__file__).resolve().parents[2]
USE = re.compile(r'GAME_REF\((Shape_\w+), ')
SPAN = 0x20     # a shape must reach this far into the record: small prefixes fit any record by chance
HEADERS = ['src/game/records.h', 'src/world/placement_records.h', 'src/flight/record_layouts.h',
           'src/render/render_layouts.h', 'src/audio/audio_records.h']


def balanced(text, i):
    d = 1
    while d:
        c = text[i]
        d += (c == '(') - (c == ')')
        i += 1
    return i


def uses(text):
    """(start, end, shape, base expression, path) for each GAME_REF(Shape, A)->path."""
    for m in USE.finditer(text):
        k = balanced(text, m.end())
        pm = re.match(r'->([A-Za-z_]\w*(?:\.[A-Za-z_]\w*)*)', text[k:])
        if pm:
            yield m.start(), k + pm.end(), m[1], text[m.end():k - 1], pm[1]


def probe(shape_paths, fields, tmp):
    lines = ['#include <stdio.h>', '#include "game/records.h"', '#include "world/placement_records.h"', '#include "flight/record_layouts.h"',
             '#include "render/render_layouts.h"', '#include "audio/audio_records.h"', '#include "game/shapes.h"', '#include "game/game_image.h"', 'int main(void){']
    for s, p in sorted(shape_paths):
        lines.append(f'printf("S {s} {p} %zu %zu %d\\n", offsetof({s},{p}), sizeof((({s}*)0)->{p}), (int)(((__typeof__((({s}*)0)->{p}))-1)<0));')
    for r, n, p, off in fields:
        lines.append(f'printf("C {r} {p} {int(off, 16)} %zu %d\\n", sizeof((({r}*)0)->{p}), (int)(((__typeof__((({r}*)0)->{p}))-1)<0));')
    lines.append('return 0;}')
    (tmp / 'probe.c').write_text('\n'.join(lines))
    subprocess.check_call([os.environ.get('HOST_CC', '/usr/bin/gcc'), '-m32', '-std=gnu11', '-w', '-DFA18_NATIVE', f'-I{ROOT}/tools/equiv/shim', f'-I{ROOT}/src', str(tmp / 'probe.c'), '-o', str(tmp / 'probe')])
    return subprocess.check_output([str(tmp / 'probe')], text=True).splitlines()


def main(apply, min_fields, only):
    tmp = pathlib.Path(os.environ.get('CLAUDE_JOB_DIR', '/tmp')) / 'tmp' / 'probe'
    tmp.mkdir(parents=True, exist_ok=True)
    files = {p: p.read_text() for p in sorted((ROOT / 'src').rglob('*.c'))}
    used = collections.defaultdict(set)
    for t in files.values():
        for s0, e0, shape, base, path in uses(t):
            used[shape].add(path)
    fields = []
    for h in HEADERS:
        fields += re.findall(r'GAME_FIELD_AT\((\w+), (\w+), ([\w.]+), (0x[0-9A-Fa-f]+)\)', (ROOT / h).read_text())
    if only:
        fields = [f for f in fields if f[0] in only]
    out = probe({(s, p) for s, ps in used.items() for p in ps}, fields, tmp)
    sf = {}
    cf = collections.defaultdict(list)
    for line in out:
        w = line.split()
        if w[0] == 'S':
            sf[(w[1], w[2])] = (int(w[3]), int(w[4]), int(w[5]))
        else:
            cf[(w[1], int(w[3]), int(w[4]))].append((w[2], int(w[5])))
    records = sorted({r for r, *_ in cf})
    choice = {}
    for s, ps in sorted(used.items()):
        fits = []
        for r in records:
            if all(sf[(s, p)][0:2] and (r, sf[(s, p)][0], sf[(s, p)][1]) in cf for p in ps):
                fits.append(r)
        offsets = {sf[(s, p)][0] for p in ps}
        if len(offsets) >= min_fields and max(offsets) >= SPAN and len(fits) == 1:
            choice[s] = fits[0]
            print(f'{s}: {fits[0]} ({len(ps)} fields)')
        elif fits and len(offsets) >= min_fields and max(offsets) >= SPAN:
            print(f'{s}: ambiguous {fits}')
    if '--missing' in sys.argv:
        # fields a record would need to cover shapes it nearly fits (all but a few used fields map)
        for s, ps in sorted(used.items()):
            offs = {sf[(s, p)][0] for p in ps}
            if len(offs) < min_fields or max(offs) < SPAN:
                continue
            for r in records:
                miss = [p for p in ps if (r, sf[(s, p)][0], sf[(s, p)][1]) not in cf]
                if miss and len(miss) <= len(ps) // 2:
                    print(f'{s} -> {r}: needs', ', '.join(f'{p} at +{sf[(s, p)][0]:#x} width {sf[(s, p)][1]} {"s" if sf[(s, p)][2] else "u"}' for p in sorted(miss)))
    if not apply:
        return
    for path, text in files.items():
        edits = []
        for s0, e0, shape, base, p in uses(text):
            if shape not in choice:
                continue
            r = choice[shape]
            off, size, signed = sf[(shape, p)]
            c = cf[(r, off, size)]
            same = [x for x in c if x[1] == signed]
            target = (same or c)[0][0]
            if same:
                edits.append((s0, e0, f'GAME_REF({r}, {base})->{target}'))
            else:
                if re.match(r'\s*(?:=(?!=)|[-+*/&|^]=|<<=|>>=|\+\+|--)', text[e0:e0 + 6]) or re.search(r'(?:\+\+|--)\s*$', text[max(0, s0 - 3):s0]):
                    continue
                ctype = f'{"" if signed else "u"}int{size * 8}_t'
                edits.append((s0, e0, f'(({ctype})GAME_REF({r}, {base})->{target})'))
        if edits:
            for a, b, rep in sorted(edits, reverse=True):
                text = text[:a] + rep + text[b:]
            path.write_text(text)
            print('rewrote', path.relative_to(ROOT), len(edits))


if __name__ == '__main__':
    a = sys.argv[1:]
    apply = '--apply' in a
    mf = 3
    if '--min-fields' in a:
        i = a.index('--min-fields'); mf = int(a[i + 1]); del a[i:i + 2]
    main(apply, mf, {x for x in a if not x.startswith('--')})
