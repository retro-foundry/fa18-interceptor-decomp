"""Reject software wide arithmetic references in the game's Amiga objects.

Read HUNK_EXT reference records, rather than searching arbitrary code bytes.
SDK/CRT implementation internals are outside the game's object audit.
"""
import re
import struct
from pathlib import Path

WIDE = re.compile(r'(?:__\w*64\w*|_IEEEDP\w*)$')


def references(path):
    data = Path(path).read_bytes()
    position, result = 0, set()

    def word():
        nonlocal position
        if position + 4 > len(data):
            raise ValueError(f'Truncated Amiga object: {path}')
        value = struct.unpack_from('>I', data, position)[0]
        position += 4
        return value

    def skip(words):
        nonlocal position
        if words > (len(data) - position) // 4:
            raise ValueError(f'Invalid Amiga object length: {path}')
        position += 4 * words

    def short():
        nonlocal position
        if position + 2 > len(data):
            raise ValueError(f'Truncated Amiga object: {path}')
        value = struct.unpack_from('>H', data, position)[0]
        position += 2
        return value

    while position < len(data):
        kind = word() & 0x3fffffff
        if kind in (999, 1000, 1001, 1002, 1009):  # unit/name/code/data/debug
            skip(word())
        elif kind == 1003:  # BSS has a size, not file bytes
            word()
        elif kind in (1004, 1005, 1006, 1015, 1016, 1017, 1021):
            # RELRELOC32 (1021), including PGO cross-section jump tables,
            # uses longword counts/targets/offsets like RELOC32.
            count = word()
            while count:
                word(); skip(count); count = word()
        elif kind == 1020:  # RELOC32SHORT: word lists
            count = short()
            while count:
                short()  # destination hunk
                if count > (len(data) - position) // 2:
                    raise ValueError(f'Invalid Amiga object length: {path}')
                position += 2 * count
                count = short()
            if position & 3:
                short()  # word-sized records pad to a longword boundary
        elif kind == 1007:  # EXT
            descriptor = word()
            while descriptor:
                extent = (descriptor & 0xffffff) * 4
                if extent > len(data) - position:
                    raise ValueError(f'Invalid external name: {path}')
                name = data[position:position + extent].rstrip(b'\0').decode('ascii')
                position += extent
                external_type = descriptor >> 24
                if external_type in (0, 1, 2, 3):
                    word()
                elif external_type >= 128:
                    if external_type in (130, 137):  # common allocation size
                        word()
                    count = word()
                    if count:
                        result.add(name)
                    skip(count)
                else:
                    raise ValueError(f'Unsupported EXT type {external_type}: {path}')
                descriptor = word()
        elif kind == 1008:  # symbol names and values
            count = word()
            while count:
                skip(count); word(); count = word()
        elif kind != 1010:
            raise ValueError(f'Unsupported Hunk {kind}: {path}')
    return result


def audit(objects):
    failures = {}
    for path in objects:
        found = sorted(name for name in references(path) if WIDE.fullmatch(name))
        if found:
            failures[Path(path).name] = found
    if failures:
        raise ValueError(f'Amiga game objects reference wide arithmetic: {failures}')
    return {'objects_checked': len(objects), 'software_64_bit_references': [],
            'double_precision_library_references': [], 'game_integer_bits': 32}
