#!/usr/bin/env python3
"""One-off extractor: the game's initial data as C struct initialisers.

    emit_game_data.py PROBE.o IMAGE.bin RELOCS.txt OUTPUT.c

PROBE.o is a 32-bit object compiled with -g whose DWARF holds `GameData` (src/game/game_vars.h).
IMAGE.bin is the 512 KB window ($C00000-$C7FFFF) as the game starts, big-endian with the original's
addresses. RELOCS.txt lists the offsets of the image words that hold addresses of the window
(from tools/native/gen_game_image.c). The output initialises native_game_image member by member,
so the compiler stores each value in the target's byte order, and writes address words as
&native_game_image... expressions. Address words that live in untyped byte regions cannot be
expressed that way; they are listed in native_image_residual_relocs for a start-up pass.

The result is game data and is committed as source on the user's instruction.
"""
import sys
from elftools.elf.elffile import ELFFile

BASE = 0xC00000
WINDOW = 0x80000

probe, image_path, relocs_path, low_path, out_path = sys.argv[1:6]
image = open(image_path, 'rb').read()
assert len(image) == WINDOW
relocs = {int(x) for x in open(relocs_path).read().split()}

elf = ELFFile(open(probe, 'rb'))
dwarf = elf.get_dwarf_info()
dies = {}
root_die = None
for cu in dwarf.iter_CUs():
    for die in cu.iter_DIEs():
        dies[die.offset] = die
        if die.tag == 'DW_TAG_typedef' and die.attributes.get('DW_AT_name') and \
                die.attributes['DW_AT_name'].value == b'GameData':
            root_die = die


def target(die):
    a = die.attributes.get('DW_AT_type')
    if a is None:
        return None
    return dies[a.value + die.cu.cu_offset]


def strip(die):
    while die is not None and die.tag in ('DW_TAG_typedef', 'DW_TAG_const_type', 'DW_TAG_volatile_type'):
        die = target(die)
    return die


def size_of(die):
    die = strip(die)
    if die.tag == 'DW_TAG_array_type':
        n = 1
        for d in dims(die):
            n *= d
        return n * size_of(target(die))
    if die.tag == 'DW_TAG_pointer_type':
        return 4
    return die.attributes['DW_AT_byte_size'].value


def dims(die):
    out = []
    for c in die.iter_children():
        if c.tag == 'DW_TAG_subrange_type':
            if 'DW_AT_upper_bound' in c.attributes:
                out.append(c.attributes['DW_AT_upper_bound'].value + 1)
            elif 'DW_AT_count' in c.attributes:
                out.append(c.attributes['DW_AT_count'].value)
            else:
                out.append(0)
    return out


def members(die):
    out = []
    for c in strip(die).iter_children():
        if c.tag == 'DW_TAG_member':
            name = c.attributes['DW_AT_name'].value.decode() if 'DW_AT_name' in c.attributes else None
            off = c.attributes['DW_AT_data_member_location'].value if 'DW_AT_data_member_location' in c.attributes else 0
            out.append((name, off, target(c)))
    return out


def has_pointer_at(die, base, offs):
    """Whether the type has a pointer-typed leaf on one of the relocation offsets."""
    die = strip(die)
    if die.tag == 'DW_TAG_pointer_type':
        return base in offs
    if die.tag == 'DW_TAG_array_type':
        et = target(die)
        es = size_of(et)
        n = size_of(die) // es if es else 0
        return any(has_pointer_at(et, base + i * es, offs) for i in range(min(n, 4096)))
    if die.tag == 'DW_TAG_structure_type':
        return any(has_pointer_at(t, base + o, offs) for _, o, t in members(die))
    if die.tag == 'DW_TAG_union_type':
        return any(has_pointer_at(t, base + o, offs) for _, o, t in members(die))
    return False


def word_leaves(die):
    """How many 2- and 4-byte integer leaves a type holds (a union counts its best member)."""
    die = strip(die)
    if die.tag == 'DW_TAG_structure_type':
        return sum(word_leaves(t) for _, _, t in members(die))
    if die.tag == 'DW_TAG_union_type':
        return max(word_leaves(t) for _, _, t in members(die))
    if die.tag == 'DW_TAG_array_type':
        n = 1
        for x in dims(die):
            n *= x
        return n * word_leaves(target(die))
    if die.tag in ('DW_TAG_base_type', 'DW_TAG_pointer_type'):
        return 1 if die.tag == 'DW_TAG_pointer_type' or die.attributes['DW_AT_byte_size'].value in (2, 4) else 0
    return 0


def choose_leaves(die, base):
    """The union member the memory dump swaps by: as `choose`, but of equally wide members one with 2- and 4-byte
    leaves rather than only bytes, so words the game writes are swapped back (a long over two words stays ambiguous)."""
    name, o, t = choose(die, base)
    ms = members(die)
    widest = max(size_of(m[2]) for m in ms)
    best = max((m for m in ms if size_of(m[2]) == widest), key=lambda m: word_leaves(m[2]))
    return best if word_leaves(t) == 0 and word_leaves(best[2]) > 0 else (name, o, t)


def choose(die, base):
    """The union member that initialises its bytes: a widest one, one holding addresses first."""
    ms = members(die)
    widest = max(size_of(t) for _, _, t in ms)
    wide = [m for m in ms if size_of(m[2]) == widest]
    for m in wide:
        if has_pointer_at(m[2], base + m[1], relocs):
            return m
    return wide[0]


def rd(off, size, signed):
    return int.from_bytes(image[off:off + size], 'big', signed=signed)


# --- address -> path ------------------------------------------------------

def addr_path(die, base, off, path):
    """Path of the outermost node starting exactly at `off`, or (path, remainder) inside a leaf."""
    die = strip(die)
    if off == base and path is not None and (not path.endswith('.') ):
        return path, 0
    if die.tag == 'DW_TAG_structure_type':
        for name, o, t in members(die):
            s = size_of(t)
            if base + o <= off < base + o + s:
                return addr_path(t, base + o, off, path + ('.' + name if name else ''))
    elif die.tag == 'DW_TAG_union_type':
        name, o, t = choose(die, base)
        return addr_path(t, base + o, off, path + ('.' + name if name else ''))
    elif die.tag == 'DW_TAG_array_type':
        d = dims(die)
        et = target(die)
        es = size_of(et)
        # multi-dimensional arrays: peel the first dimension
        inner = es
        for x in d[1:]:
            inner *= x
        i = (off - base) // inner
        sub = et if len(d) == 1 else None
        if len(d) == 1:
            return addr_path(et, base + i * es, off, path + '[%d]' % i)
        # build the remaining array's path by indexing each dimension in turn
        rem = off - base
        p = path
        stride = inner
        for k, x in enumerate(d):
            idx = rem // stride
            p += '[%d]' % idx
            rem -= idx * stride
            if k + 1 < len(d):
                stride //= d[k + 1]
        return addr_path(et, off - rem, off, p)
    return path, off - base


def address_expr(addr):
    # An offset from the object: naming the member makes the compiler search the image's thousands of members
    # for every address, which dominated the build time.
    return '(char *)&native_game_image + %d' % (addr - BASE)


root_type = target(root_die)

lines = []
covered_words = set()
native_cells = set()
residual = []


def scalar_value(die, off):
    die = strip(die)
    if die.tag == 'DW_TAG_pointer_type':
        v = rd(off, 4, False)
        if v == 0:
            return None
        covered_words.add(off)
        if BASE <= v < BASE + WINDOW:
            return '(void *)(%s)' % address_expr(v)
        return '(void *)0x%X' % v
    size = die.attributes['DW_AT_byte_size'].value
    enc = die.attributes['DW_AT_encoding'].value if 'DW_AT_encoding' in die.attributes else 7
    signed = enc in (5, 6)
    v = rd(off, size, signed)
    if size == 4 and off in relocs and BASE <= (v & 0xFFFFFFFF) < BASE + WINDOW:
        covered_words.add(off)
        return '(%s)(uintptr_t)(%s)' % ('int32_t' if signed else 'uint32_t', address_expr(v & 0xFFFFFFFF))
    if size == 4 and off in relocs:
        native_cells.add(off)   # an address outside the image (the low storage): converted at start-up, in native order
    if v == 0:
        return None
    return str(v) if v >= 0 else '(%d)' % v if v > -2 ** 31 else '(-2147483647-1)'


import os
ORIGINAL_ADDRESS_RANGES = []
if os.environ.get('ORIGINAL_ADDRESS_RANGES'):
    for line in open(os.environ['ORIGINAL_ADDRESS_RANGES']):
        line = line.split('#')[0].split()
        if len(line) == 2:
            ORIGINAL_ADDRESS_RANGES.append((int(line[0], 16) - BASE, int(line[1], 16) - BASE))


ZERO_LIST = set(w for l in open(os.environ['ZERO_FILLERS']) for w in l.split('#')[0].split()) if os.environ.get('ZERO_FILLERS') else set()
dropped_words = set()


def emit(die, base, path):
    die = strip(die)
    t = die.tag
    if path.rsplit('.', 1)[-1].startswith(('unknown_', 'unused_')) and path[1:] in ZERO_LIST:
        for w in range(base, base + size_of(die)):
            dropped_words.add(w)
        return
    if t == 'DW_TAG_structure_type':
        for name, o, mt in members(die):
            emit(mt, base + o, path + ('.' + name if name else ''))
    elif t == 'DW_TAG_union_type':
        name, o, mt = choose(die, base)
        emit(mt, base + o, path + ('.' + name if name else ''))
    elif t == 'DW_TAG_array_type':
        d = dims(die)
        et = target(die)
        es = size_of(et)
        sest = strip(et)
        scalar = sest.tag == 'DW_TAG_base_type' and not (sest.attributes['DW_AT_byte_size'].value == 4 and
                                                          any((base + i * 4) in relocs for i in range(0)))
        total = 1
        for x in d:
            total *= x
        def byte_row(off, count, row_path):
            raw = image[off:off + count]
            last = max((i for i, b in enumerate(raw) if b), default=-1)
            if last < 0:
                return
            # one string literal parses far faster than a list of element initialisers; printable ASCII stays readable
            def char(b, prev):
                if b in (0x22, 0x5c): return '\\' + chr(b)
                if b == 0x3f and prev == 0x3f: return '\\?'   # no trigraph
                if 0x20 <= b < 0x7f: return chr(b)
                return '\\%03o' % b
            text = ''.join(char(b, raw[i - 1] if i else 0) for i, b in enumerate(raw[:last + 1]))
            if last + 1 >= count:   # no room for the string's NUL: a brace list says so (a string literal would warn in gcc)
                lines.append('    %s = {%s},' % (row_path, ','.join(("'%s'" % ('\\' + chr(b) if b in (0x27, 0x5c) else chr(b))) if 0x20 <= b < 0x7f else str(b) for b in raw)))
            else:
                lines.append('    %s = "%s",' % (row_path, text))
        byte_elements = sest.tag == 'DW_TAG_base_type' and es == 1
        if len(d) == 1 and byte_elements:
            byte_row(base, total, path)
            return
        # the rows of a two-dimensional array of plain `char` are strings (signed bytes keep their element initialisers)
        char_rows = byte_elements and sest.attributes.get('DW_AT_name') is not None and sest.attributes['DW_AT_name'].value in (b'char', 'char')
        # general: recurse over every element
        strides = []
        s = es
        for x in reversed(d):
            strides.append(s)
            s *= x
        strides.reverse()

        def walk(k, off, p):
            if k == len(d):
                emit(et, off, p)
                return
            if k == len(d) - 1 and char_rows:   # the innermost row of a char array is a string
                byte_row(off, d[k], p)
                return
            for i in range(d[k]):
                walk(k + 1, off + i * strides[k], p + '[%d]' % i)
        walk(0, base, path)
    else:
        v = scalar_value(die, base)
        if v is not None:
            lines.append('    %s = %s,' % (path, v))


emit(root_type, 0, '')

leaves = []   # (offset, size) of every 2- and 4-byte integer leaf, the union members chosen as above


def collect(die, base):
    die = strip(die)
    t = die.tag
    if t == 'DW_TAG_structure_type':
        for name, o, mt in members(die):
            collect(mt, base + o)
    elif t == 'DW_TAG_union_type':
        name, o, mt = choose_leaves(die, base)
        collect(mt, base + o)
    elif t == 'DW_TAG_array_type':
        d = dims(die)
        et = target(die)
        es = size_of(et)
        total = 1
        for x in d:
            total *= x
        sest = strip(et)
        if sest.tag == 'DW_TAG_base_type' and es == 1:
            return
        for i in range(total):
            collect(et, base + i * es)
    elif t == 'DW_TAG_pointer_type':
        leaves.append((base, 4))
    elif t == 'DW_TAG_base_type':
        sz = die.attributes['DW_AT_byte_size'].value
        if sz in (2, 4):
            leaves.append((base, sz))


collect(root_type, 0)
# anonymous leading member path begins with '.', fine as a designator

pointer_words = {o for o in relocs}
residual = sorted(o for o in pointer_words if o not in covered_words)

def compact_lines(lines):
    """Consecutive `.path[i] = v,` lines of one array become one `.path = {v, [j] = w, ...},` initialiser."""
    import re
    pat = re.compile(r'^    (\..*)\[(\d+)\] = (.*),$')
    out = []
    i = 0
    while i < len(lines):
        m = pat.match(lines[i])
        if not m:
            out.append(lines[i]); i += 1; continue
        prefix = m.group(1)
        items = []
        nxt = 0
        while i < len(lines):
            m = pat.match(lines[i])
            if not m or m.group(1) != prefix or int(m.group(2)) < nxt:
                break
            idx = int(m.group(2))
            items.append(m.group(3) if idx == nxt else '[%d] = %s' % (idx, m.group(3)))
            nxt = idx + 1
            i += 1
        out.append('    %s = {%s},' % (prefix, ','.join(items)))
    return out


with open(out_path, 'w') as f:
    f.write('/* The game\'s initial data, extracted by tools/native/emit_game_data.py. Values are in the target\'s byte order;\n'
            ' * words holding addresses are expressed as addresses of members. */\n')
    f.write('#include "game/game_image.h"\n#include <stdint.h>\n\n')
    f.write('GameImage native_game_image __attribute__((aligned(4))) = {\n')
    f.write('\n'.join(compact_lines(lines)))
    f.write('\n};\n\n')
    f.write('/* Every word of the image that holds an address of the image. Those with a typed member are initialised\n'
            ' * above; native_image_relocate() converts the rest (address words in byte regions) at start-up and the\n'
            ' * lockstep dump uses the list to translate back. */\n')
    allr = sorted(r for r in relocs if not any((r + k) in dropped_words for k in range(4))
                  and not any(a <= r < b for a, b in ORIGINAL_ADDRESS_RANGES))
    f.write('const uint32_t native_image_reloc_count = %d;\n' % len(allr))
    f.write('const uint32_t native_image_reloc_offsets[%d] = {\n' % max(len(allr), 1))
    for i in range(0, len(allr), 16):
        f.write(','.join(str(x) for x in allr[i:i + 16]) + ',\n')
    f.write('};\n\n')
    f.write('/* The address cells in byte regions (no typed member): native_image_relocate() decodes their big-endian bytes and\n'
            ' * stores native pointers at start-up. */\n')
    res = sorted(o for o in relocs if o not in covered_words and o not in native_cells and not any((o + k) in dropped_words for k in range(4))
                 and not any(a <= o < b for a, b in ORIGINAL_ADDRESS_RANGES))
    nat = sorted(native_cells)
    f.write('/* Typed address cells that point outside the image: converted in native order at start-up. */\n')
    f.write('const uint32_t native_image_native_count = %d;\n' % len(nat))
    f.write('const uint32_t native_image_native_offsets[%d] = {\n' % max(len(nat), 1))
    for i in range(0, len(nat), 16):
        f.write(','.join(str(x) for x in nat[i:i + 16]) + ',\n')
    f.write('};\n\n')
    f.write('const uint32_t native_image_residual_count = %d;\n' % len(res))
    f.write('const uint32_t native_image_residual_offsets[%d] = {\n' % max(len(res), 1))
    for i in range(0, len(res), 16):
        f.write(','.join(str(x) for x in res[i:i + 16]) + ',\n')
    f.write('};\n\n')
    f.write('/* The executable\'s one hunk below the window, copied into storage at start-up. */\n')
    f.write(open(low_path).read())
if os.environ.get('LAYOUT_OUT'):
    runs = []
    for off, sz in leaves:
        if runs and runs[-1][3] == sz and runs[-1][2] == 1 and runs[-1][0] + sz == off:
            runs[-1][0] = off; runs[-1][2] = 1
            runs[-1][4] += 1
        else:
            runs.append([off, 0, 1, sz, 1])
    # [last_offset, _, _, size, count] -> (first offset, size, count): leaves of one size back to back
    out_runs = []
    i = 0
    cur = None
    for off, sz in leaves:
        if cur and cur[1] == sz and cur[0] + cur[2] * sz == off:
            cur[2] += 1
        else:
            cur = [off, sz, 1]; out_runs.append(cur)
    with open(os.environ['LAYOUT_OUT'], 'w') as lf:
        lf.write('/* The 16- and 32-bit integer leaves of the game data, as runs {first offset, size, count}; generated by tools/native/emit_game_data.py. */\n')
        lf.write('#include <stdint.h>\nconst uint32_t native_game_leaf_run_count = %d;\nconst uint32_t native_game_leaf_runs[][3] = {\n' % len(out_runs))
        for r in out_runs:
            lf.write('{%d,%d,%d},\n' % tuple(r))
        lf.write('};\n')
    print('leaves', len(leaves), 'runs', len(out_runs))
print('designators', len(lines), 'pointer words', len(relocs), 'static', len(covered_words), 'residual', len(residual))
