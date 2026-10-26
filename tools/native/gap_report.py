"""Which `unknown_*` byte arrays of GameData does a run touch?

  FA18_READ_TRAP=/tmp/trap.log python3 tools/native/lockstep_replay.py REC --peer PEER ... (the replay lets the peer exit so the trap writes its log)
  python3 tools/native/gap_report.py /tmp/trap.log

The read trap logs every access (any width) to bytes that belong to no typed leaf as RANGE lines; this lists the
`unknown_*` fields of src/game/game_vars.h (members of the image) that those ranges overlap, with the access kinds
(1 word read, 2 long read, 4 word write, 8 long write, 16 byte read, 32 byte write)."""
import os, re, subprocess, sys, tempfile

def main():
    root = os.path.join(os.path.dirname(os.path.abspath(__file__)), '..', '..')
    names = re.findall(r'^\s{4}uint8_t (unknown_[0-9A-Za-z_]+)\[(\d+)\];', open(os.path.join(root, 'src/game/game_vars.h')).read(), re.M)
    with tempfile.TemporaryDirectory() as tmp:
        c = os.path.join(tmp, 'offs.c')
        # the Vars_00 page is a separate struct: members the image does not have are dropped by retrying
        skip = set()
        while True:
            with open(c, 'w') as f:
                f.write('#include <stdio.h>\n#include <stddef.h>\n#include "game/game_image.h"\nint main(void){\n')
                for n, l in names:
                    if n not in skip: f.write('printf("%%s %%zu %s\\n","%s",offsetof(struct GameImage,%s));\n' % (l, n, n))
                f.write('return 0;}\n')
            r = subprocess.run(['clang', '-m32', '-fms-extensions', '-Wno-microsoft-anon-tag', '-I', os.path.join(root, 'src'), c, '-o', os.path.join(tmp, 'offs')], capture_output=True, text=True)
            if r.returncode == 0: break
            bad = set(re.findall(r"no member named '(unknown_[^']+)'", r.stderr))
            if not bad - skip: sys.exit(r.stderr)
            skip |= bad
        unknown = [(n, int(o), int(l)) for n, o, l in (x.split() for x in subprocess.check_output([os.path.join(tmp, 'offs')], text=True).splitlines())]
    ranges = [(int(m[1], 16), int(m[2]), int(m[3], 16)) for m in (re.match(r'RANGE ([0-9a-f]+) (\d+) kinds=([0-9a-f]+)', x) for x in open(sys.argv[1])) if m]
    touched = 0
    for n, o, l in unknown:
        hits = [(max(a, o), min(a + b, o + l) - max(a, o), k) for a, b, k in ranges if a < o + l and o < a + b]
        if hits:
            touched += 1
            print(n, hex(o), l, ' '.join('%x+%d/k%x' % h for h in hits[:6]))
    print('%d of %d unknown fields touched' % (touched, len(unknown)))

if __name__ == '__main__':
    main()
