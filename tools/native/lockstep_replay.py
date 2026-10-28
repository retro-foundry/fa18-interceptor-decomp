#!/usr/bin/env python3
"""Compare a native lockstep peer with a recording of the original (no emulator).

    python3 tools/native/lockstep_replay.py ../local/recordings/demo1.fa18rec --peer build/native/fa18_native_lockstep \\
        --adf ../local/media/fa18-original.adf [--steps N] [--demo]

Prints `DIFF step pixels` per step (the picture) and `MEMDIFF step bytes` when the recording holds a memory range.
"""
import argparse, shutil, gzip, os, struct, subprocess, sys, tempfile, time, zlib

IGNORE_MENU = (0, 150, 320, 14)   # native's "9 ... GRAPHICS OPTIONS" row, which the original lacks


def xor(a, b):
    if len(a) != len(b) or not b:
        return a
    return (int.from_bytes(a, 'little') ^ int.from_bytes(b, 'little')).to_bytes(len(a), 'little')


def load(path):
    data = open(path, 'rb').read()
    assert data[:8] == b'FA18REC1'
    at, steps, emu, mem = 8, [], b'', b''
    while at < len(data):
        step, n, m, ce, cm = struct.unpack_from('<IIIII', data, at)
        at += 20
        emu = xor(zlib.decompress(data[at:at + ce]), emu) if emu else zlib.decompress(data[at:at + ce])
        at += ce
        mem = xor(zlib.decompress(data[at:at + cm]), mem) if mem else zlib.decompress(data[at:at + cm])
        at += cm
        steps.append((emu, mem))
    return steps


def blank(img, w):
    x, y, rw, rh = IGNORE_MENU
    img = bytearray(img)
    for row in range(y, y + rh):
        img[(row * w + x) * 3:(row * w + x + rw) * 3] = bytes(rw * 3)
    return bytes(img)


PEER = None


def read_exact(f, n):
    out = b''
    while len(out) < n:
        chunk = f.read(n - len(out))
        if not chunk:
            code = PEER.wait() if PEER else None
            raise EOFError('the peer closed its output (exit status %s)' % code)
        out += chunk
    return out


def derive_latency(path, updates, count, first=2900):
    """Per update, how many iterations older than the peer's picture the original's was: {update step: 0|1|2}."""
    native, orig = {}, {}
    for line in open(path):
        i, n, o = line.split()
        native[int(i)], orig[int(i)] = n, o
    gens, last, genat = [], None, {}
    for i in range(count):
        if i in native and native[i] != last:
            gens.append(native[i]); last = native[i]
        genat[i] = len(gens) - 1
    result, carried, prev_orig = {}, 0, None
    for i in range(count):
        if i not in orig:
            continue
        if prev_orig is not None and orig[i] != prev_orig and i > first:
            top = genat[i]
            found = [top - k for k in range(3) if top - k >= 0 and gens[top - k] == orig[i]]
            if found and len(found) == 1:
                latency = top - found[0]
                before = [u for u in updates if u <= i]
                # A rise shows at the update before: that one's picture is held (it equals the one already on show).
                at = len(before) - (2 if latency > carried else 1)
                if at >= 0:
                    result[before[at]] = latency
                carried = latency
        prev_orig = orig[i]
    return result


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument('recording')
    ap.add_argument('--peer', required=True)
    ap.add_argument('--adf', required=True)
    ap.add_argument('--save-dir', default='local/save')
    ap.add_argument('--demo', action='store_true')
    ap.add_argument('--menu', action='store_true', help='start the peer in the main menu (recordings taken from the menu snapshot)')
    ap.add_argument('--steps', type=int, default=0)
    ap.add_argument('--tick-adjust', type=int, default=0, help='add this to the frame counter the transcript injects at the start (the recording has +1)')
    ap.add_argument('--clock', type=int, nargs=2, metavar=('SEC', 'USEC'), help='the original\'s clock at step 0 (read from the recorded memory when it holds $45AF2)')
    ap.add_argument('--clock-now', type=int, default=0, metavar='LEAD', help='give the peer the original\'s own clock reading recorded LEAD steps after the step (0 = the same step)')
    ap.add_argument('--column', type=int, nargs=3, metavar=('X', 'Y0', 'Y1'), help='print each step the first row in X between Y0 and Y1 whose pixel is the gauge green (orig, native); -1 = none')
    ap.add_argument('--flight-from', type=int, default=2900, help='step from which the original draws flight frames (the picture latency and early flips are derived after it)')
    ap.add_argument('--fit-delay', metavar='FILE', help='per-step picture delay (0-15 steps back) fitted to the recording, for iterations the original shows late (made by a first pass when missing): a picture-timing model, not game state')
    ap.add_argument('--force-delay', type=int, help='send this delay instead of the transcript\'s (the fitting pass)')
    ap.add_argument('--match-partial', action='store_true', help='tell the peer each original frame\'s checksum: where the original shows a page part way through a long iteration, the peer substitutes its own snapshot of that draw that equals it')
    ap.add_argument('--no-early', action='store_true', help='do not tell the peer which steps the original flipped within (an update line and a changed picture at the same step)')
    ap.add_argument('--no-clock-begin', dest='clock_begin', action='store_false', help='do not give the timers\' begin sample (the recorded previous-seconds pair) separately from the poll sample')
    ap.add_argument('--dump-range', metavar='OFF:LEN', help='have the peer dump only this (hex) range instead of the recorded one; use with --mem-offset (compared against the recorded bytes at that offset)')
    ap.add_argument('--no-clock', action='store_true', help='do not give the peer the original\'s clock phase')
    ap.add_argument('--frames', nargs=3, metavar=('FIRST', 'LAST', 'DIR'), help='save the raw RGB pictures (orig and native) of those steps, to compare one against another step')
    ap.add_argument('--hashes', metavar='FILE', help='only write "STEP native-crc orig-crc" per step (the pass that derives the latency file)')
    ap.add_argument('--latency-file', metavar='FILE', help='per-update picture latency derived from the recording (default RECORDING.latency; made by a first pass when missing)')
    ap.add_argument('--no-latency', action='store_true', help='do not give the peer the original\'s extra picture latency')
    ap.add_argument('--palette-range', action='append', default=[], metavar='A-B', help='also give the peer the recorded colour registers at steps A..B (they are given for the first 32 only)')
    ap.add_argument('--pixels', type=int, help='list differing pixels of that step (orig vs native RGB)')
    ap.add_argument('--dump', nargs=2, metavar=('STEP', 'PNG'), help='save that step as a PNG: original above, native below, differences red')
    ap.add_argument('--mem-offset', type=lambda v: int(v, 16), default=0x45700, help='image offset the recorded memory range starts at')
    ap.add_argument('--memlist', type=int, nargs='*', help='STEPS: list the differing recorded-memory bytes at those steps (image offset, orig, host)')
    ap.add_argument('--watch', action='append', default=[], help='OFFSET:LEN (hex, image offsets): print both sides when either changes')
    args = ap.parse_args()
    steps = load(args.recording)
    transcript = (gzip.open(args.recording + '.transcript.gz', 'rt') if os.path.exists(args.recording + '.transcript.gz') else open(args.recording + '.transcript')).read().split('\n')
    mem_path = os.path.join(tempfile.mkdtemp(), 'peer_mem.bin')
    cmd = [args.peer, '--lockstep', '--adf', args.adf, '--save-dir', args.save_dir, '--mem-path', mem_path]
    if args.demo:
        cmd.append('--demo')
    if args.menu:
        cmd.append('--menu')
    peer = subprocess.Popen(cmd, stdin=subprocess.PIPE, stdout=subprocess.PIPE, bufsize=0)
    global PEER
    PEER = peer
    w, h = 320, 256
    pending, index, equal = [], 0, 0
    if args.clock:
        pending.append('clock %d %d' % tuple(args.clock))
    elif not args.no_clock and steps and steps[0][1]:
        at = 0x45af2 - args.mem_offset   # READOUT_SAMPLE seconds, SAMPLE_FRACTION microseconds
        if 0 <= at and at + 8 <= len(steps[0][1]):
            first = steps[0][1]
            pending.append('clock %d %d' % (int.from_bytes(first[at:at + 4], 'big'), int.from_bytes(first[at + 4:at + 8], 'big')))
    watched = {}
    delay_back = None
    flips = {}   # step -> delay for steps whose picture flip is off the usual one step after an update
    seen = 0
    updates = []
    for l in transcript:
        if l in ('step', 'image'):
            seen += 1
        elif l.startswith('update '):
            updates.append(seen)
    for u in updates:
        if u > args.flight_from and u + 2 < len(steps):
            changed = lambda k: steps[k][0] != steps[k - 1][0]
            if changed(u):
                flips[u] = 0
            elif not changed(u + 1) and changed(u + 2):
                flips[u + 1] = 2
    latency_at = {}   # step -> latency to give the peer before that step's update
    if not args.no_latency and (not args.hashes or args.force_delay is not None) and updates:
        lat_path = args.latency_file or args.recording + '.latency'
        if not os.path.exists(lat_path):
            hash_path = os.path.join(tempfile.mkdtemp(), 'hashes.txt')
            sub = [sys.executable, os.path.abspath(__file__), args.recording, '--peer', args.peer, '--adf', args.adf, '--save-dir', args.save_dir, '--hashes', hash_path, '--no-latency']
            if args.demo: sub.append('--demo')
            if args.menu: sub.append('--menu')
            sub += ['--flight-from', str(args.flight_from)]
            if args.tick_adjust: sub += ['--tick-adjust', str(args.tick_adjust)]
            if args.steps: sub += ['--steps', str(args.steps)]
            subprocess.run(sub, check=True, stdout=subprocess.DEVNULL)
            import json
            json.dump({str(k): v for k, v in derive_latency(hash_path, updates, len(steps), args.flight_from).items()}, open(lat_path, 'w'))
        import json
        found = {int(k): v for k, v in json.load(open(lat_path)).items()}
        current = 0
        for u in sorted(updates):
            if u in found and found[u] != current:
                current = found[u]
                latency_at[u] = current
    fit = {}
    if args.fit_delay:
        args.no_early = True   # the fitted delays replace the early/late flips
        if not os.path.exists(args.fit_delay):
            hash_path = os.path.join(tempfile.mkdtemp(), 'fit_hashes.txt')
            sub = [sys.executable, os.path.abspath(__file__), args.recording, '--peer', args.peer, '--adf', args.adf, '--save-dir', args.save_dir, '--hashes', hash_path, '--force-delay', '0', '--no-early', '--flight-from', str(args.flight_from)]
            if args.demo: sub.append('--demo')
            if args.menu: sub.append('--menu')
            if args.latency_file: sub += ['--latency-file', args.latency_file]
            if args.no_latency: sub.append('--no-latency')
            if args.steps: sub += ['--steps', str(args.steps)]
            subprocess.run(sub, check=True, stdout=subprocess.DEVNULL)
            import json
            raw, want = {}, {}
            for l in open(hash_path):
                i, n, o = l.split()
                raw[int(i)], want[int(i)] = n, o
            chosen = {}
            for i in sorted(want):
                base = 1 if i >= 33 else 0   # the transcript's own delay: the smallest departure from it that shows the original's picture
                options = [d for d in range(0, 16) if i - d in raw and raw[i - d] == want[i]]
                chosen[str(i)] = min(options, key=lambda k: (abs(k - base), k)) if options else base
            json.dump(chosen, open(args.fit_delay, 'w'))
        import json
        fit = {int(k): v for k, v in json.load(open(args.fit_delay)).items()}
    if args.menu and transcript and transcript[0] == 'image':
        # a menu recording starts from the original's own screen: its colour registers and bitmap pages precede the first picture
        first_step = transcript.index('step') if 'step' in transcript else len(transcript)
        early = [l for l in transcript[1:first_step] if l.startswith('inject ffffffe ') or l.startswith('inject fffffff ')]
        keep = [l for l in transcript[1:first_step] if l not in early[:2]]
        transcript = early[:2] + ['image'] + keep + transcript[first_step:]
    palette_ranges = [tuple(int(v) for v in r.split('-')) for r in args.palette_range]
    for line in transcript:
        if line.startswith('inject ffffffe ') and index > 32 and not any(a <= index <= b for a, b in palette_ranges):
            if index == 33:   # what the recording does after its first palette steps: the usual delay, and the hold released
                pending += ['delay %d' % (1 if args.force_delay is None else args.force_delay), 'inject ffffffd 00']
            continue
        if args.tick_adjust and line.startswith('inject 458DA '):
            line = 'inject 458DA %04x' % ((int(line.split()[2], 16) + args.tick_adjust) & 0xffff)
        if args.dump_range and line.startswith('mem '):
            line = 'mem %s %s' % tuple(args.dump_range.split(':'))   # a sub-range of what was recorded: the peer dumps only this
        if line.startswith('delay ') and (args.fit_delay or args.force_delay is not None):
            if args.force_delay is not None: pending.append('delay %d' % args.force_delay)
            continue
        pending.append(line)
        if line not in ('step', 'image'):
            continue
        if line == 'step' and fit and index in fit and (index == 0 or fit.get(index - 1) != fit[index]):
            pending.insert(len(pending) - 1, 'delay %d' % fit[index])
        if line == 'step' and index in latency_at:
            pending.insert(len(pending) - 1, 'latency %d' % latency_at[index])
        if not args.no_early and line == 'step' and index > args.flight_from and index < len(steps):
            if index in flips:
                # the original's page flip came within the update's own step ('delay 0') or a step late ('delay 2')
                pending.insert(len(pending) - 1, 'delay %d' % flips[index])
                delay_back = (index + 1, 1)
            elif delay_back and delay_back[0] == index:   # back to the delay of the transcript after an early/late step
                pending.insert(len(pending) - 1, 'delay %d' % delay_back[1])
                delay_back = None
        if args.clock_now is not None and index < len(steps) and steps[index][1] and 0 <= 0x45af2 - args.mem_offset and 0x45b0a - args.mem_offset <= len(steps[index][1]):
            at = 0x45af2 - args.mem_offset + 8 * args.clock_now
            first = steps[max(0, min(index + args.clock_now, len(steps) - 1))][1]
            at = 0x45af2 - args.mem_offset
            pending.insert(len(pending) - 1, 'clocknow %d %d' % (int.from_bytes(first[at:at + 4], 'big'), int.from_bytes(first[at + 4:at + 8], 'big')))
            if args.clock_begin:   # the sample the original's timer pass began with: its previous-seconds pair ($45B02/$45B06)
                bat = 0x45b02 - args.mem_offset
                pending.insert(len(pending) - 1, 'clockbegin %d %d' % (int.from_bytes(first[bat:bat + 4], 'big'), int.from_bytes(first[bat + 4:bat + 8], 'big')))
        if args.match_partial and line == 'step' and index < len(steps):
            pending.insert(len(pending) - 1, 'want %08x' % (zlib.crc32(steps[index][0]) & 0xffffffff))
        peer.stdin.write(('\n'.join(pending) + '\n').encode())
        pending = []
        header = b''
        while not header.endswith(b'\n'):
            header += read_exact(peer.stdout, 1)
        parts = header.decode().split()
        name = parts[4]
        native = read_exact(peer.stdout, w * h * 3)
        if index >= len(steps):
            break
        emu, mem = steps[index]
        a, b = native, emu
        if name == 'menu':
            a, b = blank(a, w), blank(b, w)
        if args.hashes:
            with open(args.hashes, 'a') as hf:
                hf.write('%d %08x %08x\n' % (index, zlib.crc32(a), zlib.crc32(b)))
        diff = sum(1 for i in range(0, len(a), 3) if a[i:i + 3] != b[i:i + 3]) if a != b else 0
        print('DIFF %d %d' % (index, diff))
        if args.pixels is not None and index == args.pixels:
            shown = 0
            for i in range(0, len(a), 3):
                if a[i:i + 3] != b[i:i + 3] and shown < 400:
                    if True:
                        print('PIXEL %d,%d orig %s native %s' % ((i // 3) % w, (i // 3) // w, b[i:i + 3].hex(), a[i:i + 3].hex()))
                    shown += 1
        if args.dump and index == int(args.dump[0]):
            from PIL import Image
            im = Image.new('RGB', (w, 2 * 256))
            for y in range(256):
                for x in range(w):
                    o = (y * w + x) * 3
                    im.putpixel((x, y), tuple(b[o:o + 3]))
                    im.putpixel((x, y + 256), (255, 0, 0) if a[o:o + 3] != b[o:o + 3] else tuple(a[o:o + 3]))
            im.save(args.dump[1])
            for tag, data in (('orig', b), ('native', a)):   # the two pictures on their own
                Image.frombytes('RGB', (w, 256), bytes(data[:w * 256 * 3])).save(args.dump[1].replace('.png', '_%s.png' % tag))
        if args.column:
            cx, y0, y1 = args.column
            tops = []
            for img in (b, a):
                top = -1
                for y in range(y0, y1 + 1):
                    if img[(y * w + cx) * 3:(y * w + cx) * 3 + 3] == b'\x11\x55\x11':
                        top = y
                        break
                tops.append(top)
            print('COL %d %d %d' % (index, tops[0], tops[1]))
        equal += diff == 0
        if args.frames and int(args.frames[0]) <= index <= int(args.frames[1]):
            os.makedirs(args.frames[2], exist_ok=True)
            open(os.path.join(args.frames[2], '%d_orig.rgb' % index), 'wb').write(b)
            open(os.path.join(args.frames[2], '%d_native.rgb' % index), 'wb').write(a)
        if mem:
            deadline = time.time() + 2
            while time.time() < deadline:
                try:
                    got = open(mem_path, 'rb').read()
                except OSError:
                    got = b''
                if len(got) == len(mem):
                    break
                time.sleep(0.01)
            bad = sum(1 for x, y in zip(got, mem) if x != y)
            print('MEMDIFF %d %d' % (index, bad))
            if args.memlist and index in args.memlist:
                for i, (x, y) in enumerate(zip(got, mem)):
                    if x != y: print('MEMBYTE %d %06x orig %02x host %02x' % (index, args.mem_offset + i, y, x))
            for spec in args.watch:
                off, length = (int(v, 16) for v in spec.split(':'))
                at = off - args.mem_offset
                now = (mem[at:at + length].hex(), got[at:at + length].hex())
                if watched.get(spec) != now:
                    watched[spec] = now
                    print('WATCH %d %s orig %s host %s' % (index, spec, now[0], now[1]))
        index += 1
        if args.steps and index >= args.steps:
            break
    peer.stdin.close()
    if os.environ.get('FA18_READ_TRAP'):   # let the peer exit normally so the read trap writes its log
        try: peer.wait(timeout=60)
        except subprocess.TimeoutExpired: pass
    peer.kill()
    print('%d of %d steps equal' % (equal, index))


if __name__ == '__main__':
    main()
