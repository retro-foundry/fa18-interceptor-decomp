"""Which GameData fields contain original code? Mechanically: collect the absolute JSR/JMP targets in the original image and
list, for every field of 64 bytes or more, the targets that fall inside it (a routine entry inside a "table" means the field
is, at least partly, code)."""
import os, re, struct, subprocess, sys, tempfile

def main():
    root = os.path.join(os.path.dirname(os.path.abspath(__file__)), '..', '..')
    image = open(os.environ.get('IMAGE', os.path.join(os.environ.get('CLAUDE_JOB_DIR', '/tmp'), 'tmp/gen/image.bin')), 'rb').read()
    targets = set()
    for i in range(0, 0x5a000, 2):
        if image[i:i + 2] in (b'\x4e\xb9', b'\x4e\xf9'):
            t = struct.unpack('>I', image[i + 2:i + 6])[0]
            if 0xC00000 <= t < 0xC80000 and t % 2 == 0: targets.add(t - 0xC00000)
    text = open(os.path.join(root, 'src/game/game_vars.h')).read()
    body = text[text.index('typedef struct GAME_PACKED GameData'):] if 'typedef struct GAME_PACKED GameData' in text else text
    names = [m.group(1) for m in re.finditer(r'^    (?! )[^\n;/{}]+?\s*\**\s*(\w+)(?:\[\d+\])*;', body, re.M)]
    with tempfile.TemporaryDirectory() as tmp:
        c = os.path.join(tmp, 'o.c')
        with open(c, 'w') as f:
            f.write('#include <stdio.h>\n#include <stddef.h>\n#include "game/game_image.h"\nint main(void){\n')
            for n in names: f.write('printf("%%s %%zu %%zu\\n","%s",offsetof(struct GameImage,%s),sizeof(((struct GameImage*)0)->%s));\n' % (n, n, n))
            f.write('return 0;}\n')
        subprocess.check_call(['clang', '-m32', '-fms-extensions', '-Wno-microsoft-anon-tag', '-I', os.path.join(root, 'src'), c, '-o', os.path.join(tmp, 'o')])
        fields = [(n, int(o), int(s)) for n, o, s in (x.split() for x in subprocess.check_output([os.path.join(tmp, 'o')], text=True).splitlines())]
    for n, o, s in fields:
        if s < 64: continue
        inside = sorted(t - o for t in targets if o <= t < o + s)
        if inside: print('%-28s %#08x len %5d: %d routine entries, first at +%#x, last at +%#x' % (n, o, s, len(inside), inside[0], inside[-1]))

if __name__ == '__main__':
    main()
