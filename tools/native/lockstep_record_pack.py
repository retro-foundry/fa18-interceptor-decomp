#!/usr/bin/env python3
"""Pack the per-step files host/fa18.lua writes with `record_orig=DIR` into one compressed recording.

Run it beside the emulator (it follows the directory and deletes each step file once packed):

    python3 tools/native/lockstep_record_pack.py /dev/shm/fa18rec ../local/recordings/demo1.fa18rec

Each step stores the original's picture and memory range as the XOR with the previous step, zlib-compressed. The
transcript of lines the harness sent to the peer goes beside it as OUT.transcript.
"""
import os, struct, sys, time, zlib

MAGIC = b'FA18REC1'


def xor(a, b):
    if len(a) != len(b) or not b:
        return a
    n = len(a)
    return (int.from_bytes(a, 'little') ^ int.from_bytes(b, 'little')).to_bytes(n, 'little')


def main():
    directory, out = sys.argv[1], sys.argv[2]
    os.makedirs(os.path.dirname(os.path.abspath(out)), exist_ok=True)
    previous_emu = previous_mem = b''
    step = 0
    with open(out, 'wb') as f:
        f.write(MAGIC)
        while True:
            path = os.path.join(directory, '%06d.bin' % step)
            nxt = os.path.join(directory, '%06d.bin' % (step + 1))
            done = os.path.exists(os.path.join(directory, 'DONE'))
            if not os.path.exists(path) or not (os.path.exists(nxt) or done):
                if done and not os.path.exists(path):
                    break
                time.sleep(0.05)
                continue
            data = open(path, 'rb').read()
            n = struct.unpack_from('<I', data, 0)[0]
            emu = data[4:4 + n]
            m = struct.unpack_from('<I', data, 4 + n)[0]
            mem = data[8 + n:8 + n + m]
            c_emu = zlib.compress(xor(emu, previous_emu), 6)
            c_mem = zlib.compress(xor(mem, previous_mem), 6)
            f.write(struct.pack('<IIIII', step, len(emu), len(mem), len(c_emu), len(c_mem)) + c_emu + c_mem)
            previous_emu, previous_mem = emu, mem
            os.remove(path)
            step += 1
    transcript = os.path.join(directory, 'transcript.txt')
    if os.path.exists(transcript):
        import shutil
        import gzip
        with open(transcript, 'rb') as src, gzip.open(out + '.transcript.gz', 'wb') as dst:
            shutil.copyfileobj(src, dst)
        os.remove(transcript)
    print('packed %d steps, %.1f MB' % (step, os.path.getsize(out) / 1e6))


if __name__ == '__main__':
    main()
