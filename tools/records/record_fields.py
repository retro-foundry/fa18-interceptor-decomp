#!/usr/bin/env python3
"""Raw record-offset accessors -> ControlRecord field accesses.

    record_fields.py DIR [--files REL.c,...] [--list]

`byte(h, CONTROL_ADDR(R) + K, v)` and friends become `R->field = v` when ControlRecord names a
field of that width at +K (the offsets and widths come from GAME_FIELD_AT lines and a compiled
probe, so a mismatch cannot slip in):
    byte/word/longword(h, A, v)           ->  ((R)->f = (v))
    test_byte/test_word(h, A)             ->  ((R)->f != 0)
    bit/byte_bit(h, A, n)                 ->  (((R)->f & (1u << n)) != 0)    n a literal 0-7, byte fields
    and_byte/and_word/or_byte/or_word/add_byte/add_word(h, A, m)  ->  ((R)->f &= / |= / += (m))
Only calls whose address is CONTROL_ADDR(R) + number are touched; the helpers keep their other uses."""
import collections
import os
import pathlib
import re
import subprocess
import sys

ROOT = pathlib.Path(__file__).resolve().parents[2]
STORE = {'byte': 1, 'word': 2, 'longword': 4}
TEST = {'test_byte': 1, 'test_word': 2}
BIT = {'bit': 1, 'byte_bit': 1}
UPDATE = {'and_byte': (1, '&='), 'and_word': (2, '&='), 'or_byte': (1, '|='), 'or_word': (2, '|='),
          'add_byte': (1, '+='), 'add_word': (2, '+=')}
NAMES = set(STORE) | set(TEST) | set(BIT) | set(UPDATE)


def balanced(text, i, open_='(', close=')'):
    d = 1
    while d:
        c = text[i]
        d += (c == open_) - (c == close)
        i += 1
    return i


def split_args(s):
    out, d, cur = [], 0, ''
    for c in s:
        if c in '([{':
            d += 1
        elif c in ')]}':
            d -= 1
        if c == ',' and d == 0:
            out.append(cur); cur = ''
        else:
            cur += c
    out.append(cur)
    return [a.strip() for a in out]


def field_map():
    """(offset, size) -> field path for ControlRecord, measured with a compiled probe."""
    fields = re.findall(r'GAME_FIELD_AT\(ControlRecord, (\w+), ([\w.]+), (0x[0-9A-Fa-f]+)\)', (ROOT / 'src/game/records.h').read_text())
    tmp = pathlib.Path(os.environ.get('CLAUDE_JOB_DIR', '/tmp')) / 'tmp' / 'probe'
    tmp.mkdir(parents=True, exist_ok=True)
    lines = ['#include <stdio.h>', '#include "game/records.h"', '#include "game/game_image.h"', 'int main(void){']
    for n, p, off in fields:
        lines.append(f'printf("{p} {int(off, 16)} %zu\\n", sizeof(((ControlRecord*)0)->{p}));')
    lines.append('return 0;}')
    (tmp / 'rf.c').write_text('\n'.join(lines))
    subprocess.check_call([os.environ.get('HOST_CC', '/usr/bin/gcc'), '-m32', '-std=gnu11', '-w', '-DFA18_NATIVE', f'-I{ROOT}/tools/equiv/shim', f'-I{ROOT}/src', str(tmp / 'rf.c'), '-o', str(tmp / 'rf')])
    m = {}
    for line in subprocess.check_output([str(tmp / 'rf')], text=True).splitlines():
        p, off, size = line.split()
        m.setdefault((int(off), int(size)), p)
    return m


def rewrite(text, fm):
    # a bit helper only counts when it takes an address (some files' bit() takes a value instead)
    addr_helpers = {h for h in ('bit', 'byte_bit') if re.search(r'static \w+ %s\([^)]*gaddr \w+' % h, text)}
    # test_byte/test_word are replaced only where they return a truth value (some return the byte)
    bool_tests = {h for h in TEST if re.search(r'static int %s\([^)]*\)\s*\{[^}]*return v!=0' % h, text)}
    out, i, n = [], 0, 0
    pat = re.compile(r'\b(%s)\(' % '|'.join(sorted(NAMES, key=len, reverse=True)))
    while True:
        m = pat.search(text, i)
        if not m:
            out.append(text[i:]); break
        end = balanced(text, m.end())
        args = split_args(text[m.end():end - 1])
        name = m[1]
        am = re.fullmatch(r'CONTROL_ADDR\(\s*([\w.>-]+)\s*\)\s*\+\s*(\d+)', args[1]) if len(args) >= 2 and args[0] == 'h' else None
        if not am or text[max(0, m.start() - 1):m.start()] in '._>' and text[max(0, m.start() - 1):m.start()]:
            out.append(text[i:end]); i = end; continue
        rec, off = am[1], int(am[2])
        def field(size):
            return fm.get((off, size))
        rep = None
        if name in STORE and len(args) == 3 and field(STORE[name]):
            rep = f'({rec}->{field(STORE[name])} = {args[2]})'
        elif name in TEST and name in bool_tests and len(args) == 2 and field(TEST[name]):
            rep = f'({rec}->{field(TEST[name])} != 0)'
        elif name in BIT and name in addr_helpers and len(args) == 3 and field(1) and re.fullmatch(r'[0-7]', args[2]):
            rep = f'(({rec}->{field(1)} & (1u << {args[2]})) != 0)'
        elif name in UPDATE and len(args) == 3 and field(UPDATE[name][0]):
            rep = f'({rec}->{field(UPDATE[name][0])} {UPDATE[name][1]} {args[2]})'
        if rep is None:
            out.append(text[i:end]); i = end; continue
        out.append(text[i:m.start()] + rep); i = end; n += 1
    return ''.join(out), n


def main(only, list_only):
    fm = field_map()
    total = 0
    for p in sorted((ROOT / 'src').rglob('*.c')):
        rel = p.relative_to(ROOT / 'src').as_posix()
        if only is not None and rel not in only:
            continue
        t = p.read_text()
        new, n = rewrite(t, fm)
        if n:
            total += n
            print(rel, n)
            if not list_only:
                p.write_text(new)
    print(total, 'accesses')


if __name__ == '__main__':
    a = sys.argv[2:]
    only, lst = None, False
    if '--list' in a:
        a.remove('--list'); lst = True
    if '--files' in a:
        i = a.index('--files'); only = set(a[i + 1].split(',')); del a[i:i + 2]
    main(only, lst)
