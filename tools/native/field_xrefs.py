"""Cross-reference GameData fields with the original's code, mechanically.

  python3 tools/native/field_xrefs.py [FIELD ...]       (default: the generically named fields)

For each field it finds the 32-bit absolute operands in the original image ($C00000 + offset) that fall inside the field and
names the routine (host/routines.lua, nearest start below the instruction) and the instruction (read or write by operand
position). Reads and writes through An-relative addressing are not seen. Needs capstone and the extracted image
(tools/native/regen_game_data.sh leaves it as $T/image.bin; pass IMAGE=path)."""
import bisect, os, re, subprocess, sys, tempfile

def main():
    root = os.path.join(os.path.dirname(os.path.abspath(__file__)), '..', '..')
    image = open(os.environ.get('IMAGE', os.path.join(os.environ.get('CLAUDE_JOB_DIR', '/tmp'), 'tmp/gen/image.bin')), 'rb').read()
    routines = sorted((int(m[1], 16), m[2]) for m in re.finditer(r'\{\s*0x([0-9a-f]+),\s*"([^"]+)"', open(os.path.join(root, '..', 'host', 'routines.lua')).read()))
    starts = [a for a, _ in routines]
    text = open(os.path.join(root, 'src/game/game_vars.h')).read()
    body = text[text.index('typedef struct GAME_PACKED GameData'):] if 'typedef struct GAME_PACKED GameData' in text else text
    names = [m.group(1) for m in re.finditer(r'^    (?! )[^\n;/{}]+?\s*\**\s*(\w+)(?:\[\d+\])*;', body, re.M)]
    if len(sys.argv) > 1: want = sys.argv[1:]
    else: want = [n for n in names if re.match(r'(at|var|b|w|l)_[0-9A-Fa-f]+', n)]
    with tempfile.TemporaryDirectory() as tmp:
        c = os.path.join(tmp, 'o.c')
        with open(c, 'w') as f:
            f.write('#include <stdio.h>\n#include <stddef.h>\n#include "game/game_image.h"\nint main(void){\n')
            for n in want: f.write('printf("%%s %%zu %%zu\\n","%s",offsetof(struct GameImage,%s),sizeof(((struct GameImage*)0)->%s));\n' % (n, n, n))
            f.write('return 0;}\n')
        subprocess.check_call(['clang', '-m32', '-fms-extensions', '-Wno-microsoft-anon-tag', '-I', os.path.join(root, 'src'), c, '-o', os.path.join(tmp, 'o')])
        fields = [(n, int(o), int(s)) for n, o, s in (x.split() for x in subprocess.check_output([os.path.join(tmp, 'o')], text=True).splitlines())]
    from capstone import Cs, CS_ARCH_M68K, CS_MODE_BIG_ENDIAN, CS_MODE_M68K_040
    md = Cs(CS_ARCH_M68K, CS_MODE_BIG_ENDIAN | CS_MODE_M68K_040); md.skipdata = True
    code_end = 0x5a000
    for n, o, s in fields:
        lo, hi = 0xC00000 + o, 0xC00000 + o + s
        refs = {}
        for m in re.finditer(rb'\x00[\xc0-\xc7]..', image[:code_end]):
            a = int.from_bytes(image[m.start():m.start() + 4], 'big')
            if not lo <= a < hi: continue
            for back in (2, 4):
                ins = next(iter(md.disasm(image[m.start() - back:m.start() - back + 10], m.start() - back + 0xC00000)), None)
                if ins and ins.mnemonic != 'dc.w' and ('$%x' % a) in ins.op_str.lower().replace('$00', '$'):
                    i = bisect.bisect_right(starts, ins.address) - 1
                    r = routines[i][1] if i >= 0 else '?'
                    ops = ins.op_str.lower().split(', ')
                    kind = 'W' if len(ops) > 1 and ('$%x' % a) in ops[-1] and not ins.mnemonic.startswith(('cmp', 'tst', 'btst')) else 'R'
                    refs.setdefault(r, []).append((hex(ins.address), ins.mnemonic, kind))
                    break
        print('%s %#x len %d: %s' % (n, lo, s, '; '.join('%s %s' % (r, ' '.join('%s%s' % (m, k) for _, m, k in v[:4])) for r, v in sorted(refs.items())[:6]) if refs else 'no absolute references'))

if __name__ == '__main__':
    main()
