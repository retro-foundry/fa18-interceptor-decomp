#!/usr/bin/env python3
"""Name the raw byte, word and long accesses at a computed address.

    primitive_access.py DIR                 rewrite
    primitive_access.py --verify REV [FILE...]   expand the macros back and compare with REV

    GAME_REF(Shape_b0, A)->b0      ->  GAME_BYTE(A)     (uint8_t)
    (*GAME_REF(GameWord, A))       ->  GAME_WORD(A)     (int16_t)
    GAME_REF(Shape_l0, A)->l0      ->  GAME_LONG(A)     (uint32_t)
The macros (game/game_image.h) expand to exactly the old text, so the object code is identical."""
import pathlib
import re
import subprocess
import sys

KEY = [('GAME_REF(Shape_b0, ', '->b0', 'GAME_BYTE'), ('GAME_REF(GameWord, ', None, 'GAME_WORD'),
       ('GAME_REF(Shape_l0, ', '->l0', 'GAME_LONG')]


def close(t, k):
    d = 1
    while d:
        c = t[k]
        d += (c == '(') - (c == ')')
        k += 1
    return k


def rewrite(text):
    for key, suffix, macro in KEY:
        out, i = [], 0
        while True:
            j = text.find(key, i)
            if j < 0:
                out.append(text[i:])
                break
            k = close(text, j + len(key))
            expr = text[j + len(key):k - 1]
            if suffix and text.startswith(suffix, k) and not re.match(r'\w', text[k + len(suffix):k + len(suffix) + 1] or ' '):
                out.append(text[i:j] + f'{macro}({expr})'); i = k + len(suffix)
            elif not suffix and text[max(0, j - 2):j] == '(*' and text[k:k + 1] == ')':
                out.append(text[i:j - 2] + f'{macro}({expr})'); i = k + 1
            else:
                out.append(text[i:k]); i = k
        text = ''.join(out)
    return text


def expand(text):
    for key, suffix, macro in KEY:
        out, i = [], 0
        while True:
            j = text.find(macro + '(', i)
            if j < 0 or (j > 0 and re.match(r'[\w]', text[j - 1])):
                if j < 0:
                    out.append(text[i:]); break
                out.append(text[i:j + 1]); i = j + 1; continue
            k = close(text, j + len(macro) + 1)
            expr = text[j + len(macro) + 1:k - 1]
            rep = f'(*GAME_REF(GameWord, {expr}))' if suffix is None else f'{key}{expr}){suffix}'
            out.append(text[i:j] + rep); i = k
        text = ''.join(out)
    return text


def main(root):
    n = 0
    for p in sorted(pathlib.Path(root).rglob('*.[ch]')):
        if p.name == 'game_image.h':
            continue
        t = p.read_text()
        new = rewrite(t)
        if new != t:
            if p.suffix == '.c' and '"game/game_image.h"' not in new:
                lines = new.split('\n')
                first = min(i for i, l in enumerate(lines) if l.startswith('#include'))
                lines.insert(first + 1, '#include "game/game_image.h"')
                new = '\n'.join(lines)
            p.write_text(new); n += 1
    print(n, 'files rewritten')


def verify(rev, files):
    if not files:
        files = subprocess.check_output(['git', 'diff', '--name-only', rev, '--', 'src'], text=True).split()
    bad = 0
    for f in files:
        old = subprocess.check_output(['git', 'show', f'{rev}:{f}'], text=True)
        new = expand(open(f).read())
        new = new.replace('#include "game/game_image.h"\n', '', 1) if '"game/game_image.h"' not in old else new
        if new != old:
            bad += 1; print('DIFFERS', f)
    print(len(files) - bad, 'ok,', bad, 'differ')
    return bad != 0


if __name__ == '__main__':
    if sys.argv[1] == '--verify':
        sys.exit(verify(sys.argv[2], sys.argv[3:]))
    main(sys.argv[1])
