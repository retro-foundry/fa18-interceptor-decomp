"""Which `unknown_*` bytes does the original ever change in a run?

  ami9000_host host/fa18.lua --amiberry --script-args "snapshot=demo1.state demo continue=all imgdump=DIR:10 stop_steps=3000"
  python3 tools/native/gap_writes.py DIR

`imgdump` saves the original's 512 KB game image every few steps. A byte that differs between any two dumps was written
(with a different value) by the original; a gap none of whose bytes ever change is unwritten or constant in that run, so it is a
candidate to mark unused. Writes of the value already there, and writes undone between two dumps, are not seen: this is
a lower bound on what is written, not a read trap. Covers GameData gaps, ControlRecord fillers (each of the 16 records) and
RecordSlot fillers (each of the 20 slots)."""
import glob, os, re, subprocess, sys, tempfile

def main():
    root = os.path.join(os.path.dirname(os.path.abspath(__file__)), '..', '..')
    src = os.path.join(root, 'src')
    def members(path, struct):
        text = open(os.path.join(src, path)).read()
        body = re.search(r'typedef struct GAME_PACKED %s \{(.*?)\n\} %s;' % (struct, struct), text, re.S).group(1)
        return re.findall(r'uint8_t ((?:unknown|unused)_[0-9A-Za-z_]+)\[(\d+)\]', body)
    gd = re.findall(r'^\s{4}uint8_t ((?:unknown|unused)_[0-9A-Za-z_]+)\[(\d+)\];', open(os.path.join(src, 'game/game_vars.h')).read(), re.M)
    items = [(n, int(l), 'offsetof(struct GameImage,%s)' % n) for n, l in gd]
    for n, l in members('game/records.h', 'ControlRecord'):
        items += [('control[%d].%s' % (i, n), int(l), 'offsetof(struct GameImage,control[%d].%s)' % (i, n)) for i in range(16)]
    for n, l in members('flight/record_layouts.h', 'RecordSlot'):
        items += [('slot_table[%d].%s' % (i, n), int(l), 'offsetof(struct GameImage,slot_table[%d].%s)' % (i, n)) for i in range(20)]
    with tempfile.TemporaryDirectory() as tmp:
        c = os.path.join(tmp, 'o.c')
        skip = set()
        while True:
            with open(c, 'w') as f:
                f.write('#include <stdio.h>\n#include <stddef.h>\n#include "game/game_image.h"\nint main(void){\n')
                for k, (n, l, e) in enumerate(items):
                    if k not in skip: f.write('printf("%%s %%zu %d\\n","%s",(size_t)%s);\n' % (l, n, e))
                f.write('return 0;}\n')
            r = subprocess.run(['clang', '-m32', '-fms-extensions', '-Wno-microsoft-anon-tag', '-I', src, c, '-o', os.path.join(tmp, 'o')], capture_output=True, text=True)
            if r.returncode == 0: break
            bad = [int(m) for m in re.findall(r'o\.c:(\d+):', r.stderr)]
            if not bad: sys.exit(r.stderr)
            lines = open(c).read().split('\n')
            names = {lines[b - 1].split('"')[1] for b in bad if lines[b - 1].startswith('printf')}
            new = {k for k, (n, l, e) in enumerate(items) if n in names}
            if not new - skip: sys.exit(r.stderr)
            skip |= new
        gaps = [(n, int(o), int(l)) for n, o, l in (x.split() for x in subprocess.check_output([os.path.join(tmp, 'o')], text=True).splitlines())]
    files = sorted(glob.glob(os.path.join(sys.argv[1], 'step*.bin')))
    import numpy
    prev = numpy.fromfile(files[0], dtype=numpy.uint8)
    changed = numpy.zeros(len(prev), dtype=bool)
    for f in files[1:]:
        cur = numpy.fromfile(f, dtype=numpy.uint8)
        changed |= cur != prev
        prev = cur
    quiet = busy = 0
    for n, o, l in gaps:
        w = int(changed[o:o + l].sum())
        if w: busy += 1; print('WRITTEN %-40s %#08x len %5d changed %5d' % (n, o, l, w))
        else: quiet += 1
    print('%d gaps, %d never changed over %d dumps, %d written' % (len(gaps), quiet, len(files), busy))

if __name__ == '__main__':
    main()
