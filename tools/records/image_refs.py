#!/usr/bin/env python3
"""GAME_REF(T, FIXED_ADDRESS [+ offset]) -> a pointer from GAME_IMAGE_AT.

    nix develop .#local --command tools/records/image_refs.py [--apply]

For an address built from a named constant or hex literal, plus an optional offset, the
pointer is ((T *)GAME_IMAGE_AT(ADDRESS)) [+ offset], and GAME_IMAGE_AT fails to compile for an
address outside the image. Each site is tried on its own with a syntax-only m68k compile; a site
that does not compile (a stack frame or other low-memory address) stays a GAME_REF."""
import pathlib
import re
import subprocess
import sys

ROOT = pathlib.Path(__file__).resolve().parents[2]
SDK = ROOT / 'build/amiga-rtg-sdk/ext/CGraphX/C/Include'
FLAGS = ['-fsyntax-only', '-mcrt=nix20', '-m68040', '-msoft-float', '-O2', '-std=gnu11', '-DFA18_NATIVE', '-DFA18_AMIGA',
         '-DFA18_COMPACT_VIDEO', '-DFA18_AMIGA_PACKED_STORAGE', '-DFA18_AMIGA_RTG040', f'-I{ROOT}/build/amiga-gcc-shim',
         f'-I{ROOT}/src', f'-I{SDK}', '-include', f'{ROOT}/src/platform/runtime_memory.h']
SITE = re.compile(r'GAME_REF\((\w+), \(?((?:0x[0-9A-Fa-f]+u?)|(?:[A-Z][A-Z_0-9]+))\)?((?: \+ [^;]*?)?)\)(?=[^\w(]|$)')


def balanced_end(text, start):
    d, i = 1, start
    while d:
        c = text[i]
        d += (c == '(') - (c == ')')
        i += 1
    return i


def sites(text):
    for m in re.finditer(r'GAME_REF\((\w+), ', text):
        end = balanced_end(text, m.end())
        arg = text[m.end():end - 1].strip()
        am = re.fullmatch(r'\(?((?:0x[0-9A-Fa-f]+u?)|(?:[A-Z][A-Z_0-9]+))\)?(?:\s*\+\s*(.+))?', arg, re.S)
        if not am or m[1] in ('uint8_t',) and False:
            continue
        base, off = am[1], am[2]
        if off:
            off = re.sub(r'\(gaddr\)', '', off).strip()
            rep = f'((({m[1]} *)(GAME_IMAGE_AT({base}) + ({off}))))'
        else:
            rep = f'(({m[1]} *)GAME_IMAGE_AT({base}))'
        yield m.start(), end, rep


def compiles(path):
    return subprocess.run(['m68k-amigaos-gcc', *FLAGS, str(path)], capture_output=True).returncode == 0


def main(apply):
    kept = 0
    for path in sorted((ROOT / 'src').rglob('*.c')):
        text = path.read_text()
        todo = list(sites(text))
        if not todo:
            continue
        done = 0
        for s, e, rep in reversed(todo):
            trial = text[:s] + rep + text[e:]
            if not apply:
                done += 1
                continue
            path.write_text(trial)
            if compiles(path):
                text = trial
                done += 1
            else:
                path.write_text(text)
        if done:
            print(path.relative_to(ROOT), done, 'of', len(todo))
            kept += done
    print(kept, 'sites')


if __name__ == '__main__':
    main('--apply' in sys.argv)
