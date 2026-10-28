"""Which bytes of the original image are code? A recursive-descent sweep over the 68000 image.

  python3 tools/native/code_coverage.py [IMAGE] > coverage.bin     (one byte per image byte: 1 = reached as an instruction)

Entries are the absolute JSR/JMP/BSR targets and the longword immediates (`move.l #addr`, `lea addr`, pointers to code kept in
tables) that point into the image; the sweep follows each stream to an RTS/RTE/JMP/BRA, queueing branch targets. It misses code
reached only through computed jumps, and over-reaches if data is decoded as code, so treat it as evidence, not a verdict."""
import os, struct, sys
from capstone import Cs, CS_ARCH_M68K, CS_MODE_BIG_ENDIAN, CS_MODE_M68K_040

def coverage(image, code_limit=0x5a000):
    md = Cs(CS_ARCH_M68K, CS_MODE_BIG_ENDIAN | CS_MODE_M68K_040)
    md.detail = True
    entries = set()
    for i in range(0, code_limit - 5, 2):
        w = image[i:i + 2]
        if w in (b'\x4e\xb9', b'\x4e\xf9'):
            t = struct.unpack('>I', image[i + 2:i + 6])[0]
            if 0xC00000 <= t < 0xC80000 and t % 2 == 0: entries.add(t - 0xC00000)
        elif w in (b'\x20\x7c', b'\x22\x7c', b'\x24\x7c', b'\x26\x7c', b'\x28\x7c', b'\x2a\x7c', b'\x2c\x7c', b'\x2e\x7c', b'\x23\xfc', b'\x2f\x3c', b'\x41\xf9', b'\x43\xf9', b'\x45\xf9', b'\x47\xf9', b'\x49\xf9', b'\x4b\xf9'):
            t = struct.unpack('>I', image[i + 2:i + 6])[0] if w[0] != 0x23 else struct.unpack('>I', image[i + 2:i + 6])[0]
            if 0xC00000 <= t < 0xC80000 and t % 2 == 0: entries.add(t - 0xC00000)
    covered = bytearray(len(image))
    queue = sorted(entries)
    seen = set()
    while queue:
        a = queue.pop()
        while 0 <= a < code_limit and not covered[a] and a % 2 == 0:
            ins = next(iter(md.disasm(image[a:a + 12], a + 0xC00000)), None)
            if ins is None or ins.mnemonic in ('dc.w', 'illegal') : break
            for k in range(ins.size): covered[a + k] = 1
            nxt = a + ins.size
            m = ins.mnemonic.split('.')[0]
            target = None
            if m in ('bra', 'bsr', 'bne', 'beq', 'bge', 'blt', 'bgt', 'ble', 'bhi', 'bls', 'bcc', 'bcs', 'bpl', 'bmi', 'bvc', 'bvs', 'dbra', 'dbf', 'dbeq', 'dbne', 'dbt', 'dbcc', 'dbcs', 'dbge', 'dblt', 'dbgt', 'dble', 'dbhi', 'dbls', 'dbmi', 'dbpl'):
                ops = ins.op_str.split(',')[-1].strip()
                if ops.startswith('$'):
                    try: target = int(ops[1:], 16) - 0xC00000
                    except ValueError: pass
            if target is not None and 0 <= target < code_limit and target not in seen:
                seen.add(target); queue.append(target)
            if m in ('rts', 'rte', 'rtr', 'jmp', 'bra'): break
            a = nxt
    return covered

if __name__ == '__main__':
    path = sys.argv[1] if len(sys.argv) > 1 else os.path.join(os.environ.get('CLAUDE_JOB_DIR', '/tmp'), 'tmp/gen/image.bin')
    sys.stdout.buffer.write(bytes(coverage(open(path, 'rb').read())))
