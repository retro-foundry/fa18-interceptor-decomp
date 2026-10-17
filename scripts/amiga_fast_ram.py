"""Require Fast RAM for executable segments; DMA pools allocate separately."""
import struct


def linker_config(vbcc, output):
    # Include SDK/CRT and both compiler section spellings. Check the resulting
    # executable too: a new section must never silently escape this policy.
    names = ('CODE', 'DATA', 'BSS', 'code', 'data', 'bss', '__MERGED', '.text', '.text.startup',
             '.rodata', '.data', '.bss', '.ctors', '.dtors', '.text.hot',
             '.text.unlikely', '.gcov_info')
    attributes = ''.join(f' -hunkattr {name}=4' for name in names)
    lines = (vbcc / 'config/aos68k').read_text().splitlines()
    if not any(line.startswith('-ld=') for line in lines):
        raise ValueError('Amiga compiler configuration has no linker command')
    output.write_text('\n'.join(line + attributes if line.startswith(('-ld=', '-ldv=', '-l2=', '-l2v='))
                                else line for line in lines) + '\n')
    return '+' + str(output)


def audit(path):
    data = path.read_bytes()
    position = 0

    def word():
        nonlocal position
        if position + 4 > len(data):
            raise ValueError(f'Truncated Amiga executable header: {path}')
        value = struct.unpack_from('>I', data, position)[0]
        position += 4
        return value

    if word() != 1011:
        raise ValueError(f'Not an Amiga Hunk executable: {path}')
    length = word()
    while length:
        position += length * 4
        length = word()
    count, first, last = word(), word(), word()
    if not count or first != 0 or last != count - 1:
        raise ValueError(f'Unsupported Amiga segment table: {path}')
    segments = []
    for index in range(count):
        descriptor = word()
        flags = descriptor >> 30
        attributes = word() if flags == 3 else {0: 0, 1: 2, 2: 4}[flags]
        if not attributes & 4 or attributes & 2:
            raise ValueError(f'{path}: segment {index} does not require Fast RAM')
        segments.append({'bytes': (descriptor & 0x3fffffff) * 4, 'memory': 'Fast'})
    return {'segments': segments, 'bytes': sum(s['bytes'] for s in segments)}
