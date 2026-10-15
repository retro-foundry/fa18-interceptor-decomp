"""Generate exact integer reciprocals offline; no target floating point or divides."""
from pathlib import Path
import sys


def generate(output):
    rows = ['/* Generated exact floor(2^32 / d), d=2..65535. */',
            '#include <stdint.h>', 'const uint32_t native_reciprocal16[65536]={']
    for first in range(0, 65536, 8):
        rows.append(','.join(f'{((1 << 32) // d) if d > 1 else 0}u'
                             for d in range(first, first + 8)) + ',')
    rows.append('};\n')
    output.write_text('\n'.join(rows), encoding='ascii')


if __name__ == '__main__':
    generate(Path(sys.argv[1]))
