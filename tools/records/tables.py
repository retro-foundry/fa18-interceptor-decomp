#!/usr/bin/env python3
"""Merge the scalar members of a fixed table in game_vars.h into one array and
rewrite its indexed rd_/wr_ accesses as array indexing.

    tables.py analyze|apply SRC

A member qualifies when the code indexes it with a stride equal to the access
width, e.g. `rd_u32(GAME_ADDR(Vars_C0, Vars_C0_base, sound_voices) + 4*slot)`.
The run of same-typed members at the following addresses (`sound_voices_04`, ...)
and the unnamed bytes after it become `sound_voices[N]`; uses of the merged
members become `sound_voices[k]`."""
import collections
import pathlib
import re
import sys

sys.path.insert(0, str(pathlib.Path(__file__).parent))
from structify import skip, split_call  # noqa: E402

WIDTH = {'u8': 1, 's8': 1, 'u16': 2, 's16': 2, 'u32': 4, 's32': 4}
CTYPE = {'uint8_t': 1, 'int8_t': 1, 'uint16_t': 2, 'int16_t': 2, 'uint32_t': 4, 'int32_t': 4}
IMAGE_PAGE = re.compile(r'Vars_C([0-5])$')
CASTS = r'\(\s*(?:gaddr|int32_t|int16_t|uint32_t|uint16_t|int|unsigned)\s*\)\s*'


def index_of(offset, width):
    """The index expression when `offset` is `width * index`, else None."""
    core = re.sub(CASTS, '', offset.strip()).strip()
    while core.startswith('(') and core.endswith(')') and split_call('x' + core, 1)[1] == len(core) + 1:
        core = core[1:-1].strip()
    m = re.fullmatch(r'(\d+)u?\s*\*\s*(.+)|(.+?)\s*\*\s*(\d+)u?', core, re.S)
    if m:
        k, e = (int(m[1]), m[2]) if m[1] else (int(m[4]), m[3])
        return e.strip() if k == width else None
    m = re.fullmatch(r'(.+?)\s*<<\s*(\d)', core, re.S)
    if m and (1 << int(m[2])) == width:
        return m[1].strip()
    if width == 1 and not re.search(r'[-+*/&|^<>?]', re.sub(r'\[[^\]]*\]', '', core)):
        return core
    return None


def parse_vars(text):
    """{struct: [lines]} for the Vars_* structs."""
    out = {}
    for m in re.finditer(r'typedef struct GAME_PACKED (Vars_\w+) \{\n(.*?)\n\} \1;', text, re.S):
        out[m[1]] = m[2].split('\n')
    return out


def top_members(lines):
    """[(line index, ctype, name, offset)] for top-level plain scalar members."""
    out, depth = [], 0
    for i, l in enumerate(lines):
        if re.match(r'    union ', l) or re.match(r'    struct ', l):
            depth += 1
        if depth:
            if re.match(r'    \} \w+;', l):
                depth -= 1
            continue
        m = re.match(r'    (u?int(?:8|16|32)_t) (\w+); /\* \+([0-9A-F]+)', l)
        if m:
            out.append((i, m[1], m[2], int(m[3], 16)))
    return out


def find_accesses(files):
    """{(Vars_X, member): {width: count}} for strided indexed accesses."""
    found = collections.defaultdict(collections.Counter)
    pat = re.compile(r'\b(rd|wr)_(u8|s8|u16|s16|u32|s32)\(')
    for p in files:
        t = p.read_text()
        for mm in pat.finditer(t):
            try:
                args, _ = split_call(t, mm.end() - 1)
            except Exception:
                continue
            g = re.match(r'GAME_ADDR\((Vars_\w+), \1_base, (\w+)\)\s*\+\s*(.*)$', args[0], re.S)
            if g and index_of(g[3], WIDTH[mm[2]]) is not None:
                found[(g[1], g[2])][WIDTH[mm[2]]] += 1
    return found


def plan(vars_text, found):
    structs = parse_vars(vars_text)
    result = []
    for (vt, name), widths in sorted(found.items()):
        if vt not in structs or len(widths) != 1:
            continue
        width = next(iter(widths))
        members = top_members(structs[vt])
        by_off = {m[3]: m for m in members}
        first = next((m for m in members if m[2] == name), None)
        if not first or CTYPE[first[1]] != width:
            continue
        run = [first]
        while (first[3] + width * len(run)) in by_off and by_off[first[3] + width * len(run)][1] == first[1] \
                and by_off[first[3] + width * len(run)][0] == run[-1][0] + 1:
            run.append(by_off[first[3] + width * len(run)])
        end = first[3] + width * len(run)
        extra, unknown_len, unknown_line = 0, 0, None
        nxt = run[-1][0] + 1
        if nxt < len(structs[vt]):
            m = re.match(r'    uint8_t unknown_([0-9A-F]+)\[(\d+)\];', structs[vt][nxt])
            if m and int(m[1], 16) == end:
                unknown_len, unknown_line = int(m[2]), nxt
                extra = unknown_len // width
        n = len(run) + extra
        doc = re.search(r'(?:byte|word|long)\[(\d+)\]', structs[vt][first[0]])
        if doc and len(run) <= int(doc[1]) < n:
            n = int(doc[1])           # the documented length, not every unnamed byte after it
            extra = n - len(run)
        if n >= 2:
            result.append({'struct': vt, 'name': name, 'type': first[1], 'width': width, 'run': run,
                           'extra': extra, 'unknown_len': unknown_len, 'unknown': unknown_line, 'n': n,
                           'uses': sum(widths.values())})
    return result


def main(mode, root):
    files = [p for p in sorted(pathlib.Path(root).rglob('*')) if p.suffix in ('.c', '.h')]
    vars_path = pathlib.Path(root, 'game/game_vars.h')
    vars_text = vars_path.read_text()
    tables = plan(vars_text, find_accesses([p for p in files if p.suffix == '.c']))
    # tables must not overlap each other
    taken, kept = set(), []
    for t in tables:
        span = {(t['struct'], m[2]) for m in t['run']}
        if not span & taken:
            kept.append(t)
            taken |= span
    tables = kept
    for t in tables:
        print(f"{t['struct']}.{t['name']}: {t['type']}[{t['n']}] (run {len(t['run'])}, +{t['extra']} from unnamed bytes), {t['uses']} indexed accesses")
    print(len(tables), 'tables,', sum(t['uses'] for t in tables), 'indexed accesses')
    if mode != 'apply':
        return
    apply_tables(files, vars_path, vars_text, tables)


def apply_tables(files, vars_path, vars_text, tables):
    structs = parse_vars(vars_text)
    # 1. the layout: edit each struct once, by the original line numbers
    new_text = vars_text
    by_struct = collections.defaultdict(list)
    for t in tables:
        by_struct[t['struct']].append(t)
    for vt, group in by_struct.items():
        lines = structs[vt]
        edited = list(lines)
        for t in group:
            first = t['run'][0]
            edited[first[0]] = re.sub(rf"\b{first[2]};", f"{first[2]}[{t['n']}];", edited[first[0]], count=1)
            for m in t['run'][1:]:
                edited[m[0]] = None
            if t['unknown'] is not None:
                left = t['unknown_len'] - t['extra'] * t['width']
                if left:
                    end = first[3] + t['width'] * t['n']
                    edited[t['unknown']] = f"    uint8_t unknown_{end:X}[{left}];"
                else:
                    edited[t['unknown']] = None
            for m in t['run'][1:]:
                new_text = re.sub(rf"^GAME_FIELD_AT\({vt}, {m[2]}, {m[2]}, 0x[0-9A-F]+\);\n", '', new_text, flags=re.M)
        new_text = new_text.replace('\n'.join(lines), '\n'.join(l for l in edited if l is not None), 1)
    vars_path.write_text(new_text)
    # 2. uses
    alias = {}      # (struct, merged member) -> (array name, k)
    arrays = {}
    for t in tables:
        arrays[(t['struct'], t['name'])] = t
        for k, m in enumerate(t['run']):
            alias[(t['struct'], m[2])] = (t['name'], k)

    def member_ref(vt):
        return (f'native_game_image.page.c{IMAGE_PAGE.match(vt)[1]}.vars' if IMAGE_PAGE.match(vt)
                else f'GAME_REF({vt}, {vt}_base)->')

    for p in files:
        t = p.read_text()
        orig = t
        # indexed accesses first
        pat = re.compile(r'\b(rd|wr)_(u8|s8|u16|s16|u32|s32)\(')
        out, last = [], 0
        for mm in list(pat.finditer(t)):
            if mm.start() < last:
                continue
            try:
                args, after = split_call(t, mm.end() - 1)
            except Exception:
                continue
            g = re.match(r'GAME_ADDR\((Vars_\w+), \1_base, (\w+)\)\s*\+\s*(.*)$', args[0], re.S)
            if not g or (g[1], g[2]) not in arrays:
                continue
            tb = arrays[(g[1], g[2])]
            if WIDTH[mm[2]] != tb['width']:
                continue
            idx = index_of(g[3], tb['width'])
            if idx is None:
                continue
            ref = member_ref(g[1])
            ref = f'{ref}.{g[2]}[{idx}]' if IMAGE_PAGE.match(g[1]) else f'{ref}{g[2]}[{idx}]'
            decl = tb['type']
            want = {'u8': 'uint8_t', 's8': 'int8_t', 'u16': 'uint16_t', 's16': 'int16_t', 'u32': 'uint32_t', 's32': 'int32_t'}[mm[2]]
            out.append(t[last:mm.start()])
            if mm[1] == 'rd':
                out.append(ref if want == decl else f'(({want}){ref})')
            else:
                rest = t[after:].lstrip()
                value = ', '.join(args[1:])
                out.append(f'{ref} = {value}' if rest.startswith(';') else f'((void)({ref} = {value}))')
            last = after
        out.append(t[last:])
        t = ''.join(out)
        # scalar uses of the array head and of the merged members
        for (vt, name), (arr, k) in alias.items():
            ref = member_ref(vt)
            if IMAGE_PAGE.match(vt):
                t = re.sub(rf'(native_game_image\.page\.c{IMAGE_PAGE.match(vt)[1]}\.vars)\.{name}\b(?!\s*\[)',
                           rf'\1.{arr}[{k}]', t)
            else:
                t = re.sub(rf'(GAME_REF\({vt}, {vt}_base\)->){name}\b(?!\s*\[)', rf'\g<1>{arr}[{k}]', t)
            if name != arr:
                t = t.replace(f'GAME_ADDR({vt}, {vt}_base, {name})', f'GAME_ADDR({vt}, {vt}_base, {arr}[{k}])')
        if t != orig:
            p.write_text(t)


if __name__ == '__main__':
    main(sys.argv[1], sys.argv[2])
