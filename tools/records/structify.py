#!/usr/bin/env python3
"""Turn the typed-accessor macros into plain struct field accesses.

Run last, on a tree the other generators have converted. For every
GAME_GET/GAME_SET/GAME_ADDR/GAME_*_OFF/GAME_VAR_* call it looks up the field in
the layout headers and writes the member access instead:

    GAME_GET(Voice, v, length)          -> GAME_REF(Voice, v)->length
    GAME_SET(Voice, v, length, 0)       -> GAME_REF(Voice, v)->length = 0
    GAME_VAR_GET(Vars_C4, view_mode)    -> GAME_REF(Vars_C4, Vars_C4_base)->view_mode
    GAME_GET_OFF(u16, T, b, f, off)     -> rd_u16(GAME_ADDR(T, b, path) + off)

A base that lies `shift` bytes into its struct (locals below a frame pointer)
becomes `(base) - shift`. The per-field _at_/_get_/_set_ macros are then deleted
from the headers; the GAME_FIELD_AT layout checks stay.

    structify.py DIR...        rewrite the .c/.h files under each DIR in place
"""
import pathlib
import re
import sys

CTYPE = {'u8': 'uint8_t', 's8': 'int8_t', 'u16': 'uint16_t', 's16': 'int16_t',
         'u32': 'uint32_t', 's32': 'int32_t'}
FIELD_AT = re.compile(r'GAME_FIELD_AT\((\w+), (\w+), ([^,]+), 0x([0-9A-F]+)\);')
SHIFT = re.compile(r'base address points 0x([0-9A-F]+) bytes into (\w+):')
ACCESSOR = re.compile(r'^#define (\w+?)_(?:at|get|set)_(\w+)\(.*$\n', re.M)
# macro -> (argument roles); roles: s suffix, T type, b base, f field, o offset, v value...
FORMS = {
    'GAME_GET': 'Tbf', 'GAME_SET': 'Tbfv', 'GAME_ADDR': 'Tbf', 'GAME_GET_AS': 'sTbf',
    'GAME_GET_OFF': 'sTbfo', 'GAME_SET_OFF': 'sTbfov',
    'GAME_VAR_GET': 'Tf', 'GAME_VAR_SET': 'Tfv', 'GAME_VAR_ADDR': 'Tf',
    'GAME_VAR_GET_AS': 'sTf', 'GAME_VAR_GET_OFF': 'sTfo', 'GAME_VAR_SET_OFF': 'sTfov',
}
IDENT = re.compile(r'[A-Za-z_]\w*')


def layouts(roots):
    fields, shifts = {}, {}
    for root in roots:
        for path in pathlib.Path(root).rglob('*.h'):
            text = path.read_text()
            for m in FIELD_AT.finditer(text):
                fields[(m[1], m[2])] = m[3]
            for m in SHIFT.finditer(text):
                shifts[m[2]] = int(m[1], 16)
    return fields, shifts


def skip(text, i):
    """End of the comment, string or character literal starting at i, or i."""
    if text.startswith('/*', i):
        return text.index('*/', i + 2) + 2
    if text.startswith('//', i):
        j = text.find('\n', i)
        return len(text) if j < 0 else j
    if text[i] in '"\'':
        q, j = text[i], i + 1
        while text[j] != q:
            j += 2 if text[j] == '\\' else 1
        return j + 1
    return i


def split_call(text, i):
    """Arguments of the call whose '(' is at i, and the index after its ')'."""
    depth, args, start, j = 0, [], i + 1, i
    while True:
        k = skip(text, j)
        if k != j:
            j = k
            continue
        c = text[j]
        if c in '([{':
            depth += 1
        elif c in ')]}':
            depth -= 1
            if depth == 0:
                args.append(text[start:j])
                return [a.strip() for a in args], j + 1
        elif c == ',' and depth == 1:
            args.append(text[start:j])
            start = j + 1
        j += 1


class Converter:
    def __init__(self, fields, shifts):
        self.fields, self.shifts = fields, shifts

    def base(self, T, b):
        shift = self.shifts.get(T, 0)
        return b if not shift else f'({b}) - {shift}u'

    def member(self, T, f):
        try:
            return self.fields[(T, f)]
        except KeyError:
            raise SystemExit(f'no layout for {T}.{f}')

    def build(self, name, a, statement):
        roles = FORMS[name]
        d = {r: a[i] for i, r in enumerate(roles)}
        if 'v' in d:
            d['v'] = ', '.join(a[roles.index('v'):])
        T = d['T']
        b = d.get('b', f'{T}_base')
        path = self.member(T, d['f'])
        ref = f'GAME_REF({T}, {self.base(T, b)})'
        if T == 'ControlRecord' and name in ('GAME_GET', 'GAME_SET', 'GAME_GET_AS'):
            ref = f'CONTROL_RECORD({b})'
        if name.startswith('GAME_VAR_') and re.fullmatch(r'Vars_C[0-5]', T):
            ref = f'native_game_image.page.c{T[-1]}.vars'
        addr = f'GAME_ADDR({T}, {self.base(T, b)}, {path})'
        kind = name.replace('GAME_VAR_', 'GAME_')
        if kind == 'GAME_GET':
            return f'{ref}.{path}' if ref.startswith('native_game_image') else f'{ref}->{path}'
        if kind == 'GAME_SET':
            assign = (f'{ref}.{path}' if ref.startswith('native_game_image') else f'{ref}->{path}') + f' = {d["v"]}'
            return assign if statement else f'((void)({assign}))'
        if kind == 'GAME_ADDR':
            return addr
        if kind == 'GAME_GET_AS':
            return f'(({CTYPE[d["s"]]}){ref}.{path})' if ref.startswith('native_game_image') else f'(({CTYPE[d["s"]]}){ref}->{path})'
        if kind == 'GAME_GET_OFF':
            return f'rd_{d["s"]}({addr} + {d["o"]})'
        return f'wr_{d["s"]}({addr} + {d["o"]}, {d["v"]})'

    def convert(self, text):
        out, i, n = [], 0, len(text)
        while i < n:
            j = skip(text, i)
            if j != i:
                out.append(text[i:j])
                i = j
                continue
            m = IDENT.match(text, i)
            if not m:
                out.append(text[i])
                i += 1
                continue
            name, end = m[0], m.end()
            k = end
            while k < n and text[k] in ' \t':
                k += 1
            if name in FORMS and k < n and text[k] == '(' and (i == 0 or not (text[i-1].isalnum() or text[i-1] == '_')):
                args, after = split_call(text, k)
                args = [self.convert(a) for a in args]
                rest = after
                while rest < n and text[rest] in ' \t':
                    rest += 1
                statement = rest < n and text[rest] == ';'
                out.append(self.build(name, args, statement))
                i = after
            else:
                out.append(name)
                i = end
        return ''.join(out)


def main(dirs):
    fields, shifts = layouts(dirs)
    conv = Converter(fields, shifts)
    count = 0
    for root in dirs:
        for path in sorted(pathlib.Path(root).rglob('*')):
            if path.suffix not in ('.c', '.h') or path.name == 'record.h':
                continue
            text = path.read_text()
            new = ACCESSOR.sub(lambda m: '' if (m[1], m[2]) in fields else m[0], conv.convert(text))
            if new != text:
                path.write_text(new)
                count += 1
    print(f'rewrote {count} files')


if __name__ == '__main__':
    main(sys.argv[1:])
