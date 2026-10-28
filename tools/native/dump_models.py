"""Survey the original's model data from the extracted image (see docs/MODEL_DATA.md).

  python3 tools/native/dump_models.py [IMAGE] [DESCRIPTOR ...]

A model descriptor (134 of them at $C22048, 20 bytes each) names a placement routine, a pointer to the model's parameter block
(`data`, the base all of the model's word offsets are relative to; the block starts with the range gates), the control stream
(the same address for most models), an auxiliary stream (the cockpit view of an aircraft) and a face list. A range gate is a
distance word (bit 14 set: a 6-byte gate, otherwise a 4-byte one with an offset to continue at) that draw_model compares with
the model's range; the first gate that fails ends the chain and the word after it picks the ModelBound record. The gates are
listed as `distance->+offset` and `distance:b14`; the ending code is shown as `end(code)`."""
import os, struct, sys

ROUTINES = {0xC1ED48: 'model', 0xC1EE14: 'model', 0xC1ED4C: 'aircraft', 0xC096BC: 'ground_hi', 0xC096CA: 'ground_lo'}   # C1ED48 aliases C1EE14; C1ED4C adds the aircraft gates; the C096xx ones are the ground descriptors

def main():
    args = sys.argv[1:]
    path = args[0] if args and not args[0].isdigit() else os.path.join(os.environ.get('CLAUDE_JOB_DIR', '/tmp'), 'tmp/gen/image.bin')
    which = [int(a) for a in args if a.isdigit()]
    image = open(path, 'rb').read()
    u32 = lambda a: struct.unpack_from('>I', image, a - 0xC00000)[0]
    u16 = lambda a: struct.unpack_from('>H', image, a - 0xC00000)[0]
    s16 = lambda a: struct.unpack_from('>h', image, a - 0xC00000)[0]
    base = 0xC22048
    count = 134
    for k in range(count):
        if which and k not in which: continue
        r, data, ctl, aux, faces = (u32(base + 20 * k + 4 * i) for i in range(5))
        if not (r or data): continue
        steps = []
        a = ctl
        while a and 0xC00000 <= a < 0xC80000:
            code = u16(a)
            if code & 0x8000: steps.append('end(%04x)' % code); break
            dist = code & 0x3fff
            if code & 0x4000: steps.append('%d:b14' % dist); a += 6
            else: steps.append('%d->+%x' % (dist, s16(a + 2))); a += 4
            if len(steps) > 8: steps.append('...'); break
        head = u16(data) if 0xC00000 <= data < 0xC80000 else None
        print('%3d %-8s data %06x ctl %06x aux %06x faces %06x head %s gates %s' % (
            k, ROUTINES.get(r, '%06x' % r), data & 0xFFFFFF, ctl & 0xFFFFFF, aux & 0xFFFFFF, faces & 0xFFFFFF,
            '%04x' % head if head is not None else '-', ' '.join(steps)))

if __name__ == '__main__':
    main()
