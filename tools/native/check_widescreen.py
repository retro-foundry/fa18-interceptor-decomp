"""Qualify aspect changes independently of live game state and PCM."""
import argparse
import hashlib
import json
import os
from pathlib import Path
import subprocess
import tempfile

ROOT = Path(__file__).resolve().parents[2]
RATIOS = ('16:10', '16:9', '21:9', '43:18', '64:27', '32:10', '32:9')


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('--runner', type=Path, required=True)
    args = parser.parse_args()
    env = dict(os.environ, SDL_VIDEODRIVER='dummy', SDL_AUDIODRIVER='dummy')
    with tempfile.TemporaryDirectory(prefix='widescreen-', dir=ROOT / 'build') as directory:
        work = Path(directory)
        events = [(1800, 32, 2), (3000, 50, 2), (4100, 13, 2), (5000, 50, 2),
                  (5400, 49, 2), (6100, 13, 2), (6250, ord('='), 1750),
                  (6450, ord('p'), 2), (6550, ord('p'), 2),
                  (6700, 0x4000005a, 2), (6800, 0x40000060, 2)]
        rows = sorted((t, key, down) for tick, key, hold in events
                      for t, down in ((tick, 1), (tick + hold, 0)))
        replay = work / 'input.e9k'
        replay.write_text('E9K_INPUT_V1\n' + ''.join(f'F {t} K {key} 0 0 {down}\n' for t, key, down in rows))

        def run(name, ratio, rate=30, window=False):
            command = [str(args.runner.resolve()), '--save-dir', str(work / name),
                       '--frames', '12' if window else '7000', '--timing', 'fixed',
                       '--render-hz', str(rate), '--clock', 'pal',
                       '--memory-report', str(work / f'{name}.memory.json'),
                       '--presentation-ppm', str(work / f'{name}.view.ppm')]
            if ratio:
                command += ['--aspect', ratio]
            if window:
                command += ['--hidden']
            else:
                command += ['--headless', '--replay', str(replay), '--data-out', str(work / f'{name}.dat'),
                            '--ppm', str(work / f'{name}.ppm'), '--wav', str(work / f'{name}.wav')]
            result = subprocess.run(command, cwd=ROOT, env=env, capture_output=True, text=True,
                                    timeout=90, check=True)
            memory = json.loads((work / f'{name}.memory.json').read_text())
            assert memory['project_gameplay_heap_violations'] == memory['sdl_failures'] == 0
            image = (work / f'{name}.view.ppm').read_bytes()
            magic, size, maximum, pixels = image.split(b'\n', 3)
            assert magic == b'P6' and maximum == b'255'
            width, height = map(int, size.split())
            assert height == 256 and len(pixels) == width * height * 3
            digests = None if window else {suffix: hashlib.sha256((work / f'{name}.{suffix}').read_bytes()).hexdigest()
                                          for suffix in ('dat', 'ppm', 'wav')}
            return json.loads(result.stdout), digests, width, pixels

        baseline = run('original', 'original')
        assert baseline[0]['hud_frames'] > 100
        extended_base = run('vertical-base', '5:4')
        assert extended_base[:2] == baseline[:2]
        base_left = (extended_base[2] - 320) // 2
        base_centre = b''.join(extended_base[3][(y * extended_base[2] + base_left) * 3:
                                                (y * extended_base[2] + base_left + 320) * 3]
                               for y in range(256))
        for ratio in RATIOS:
            result = run(ratio.replace(':', '-'), ratio)
            assert result[:2] == baseline[:2], ratio
            n, d = map(int, ratio.split(':'))
            expected = ((256 * 11 * n + 10 * d) // (20 * d)) * 2
            assert result[2] == expected, ratio
            left = (expected - 320) // 2
            centre = b''.join(result[3][(y * expected + left) * 3:(y * expected + left + 320) * 3]
                              for y in range(256))
            assert centre == base_centre, ratio
        for ratio in ('16:9', '32:9'):
            assert run('fast-' + ratio.replace(':', '-'), ratio, 144)[:2] == baseline[:2]
        # Dummy display desktop is 1024:768. Default must select the screen,
        # independently of the initial window or its old 320:256 surface.
        default = run('default-screen', None, window=True)
        screen = run('screen', 'screen', window=True)
        assert default[2:] == screen[2:] and default[2] == 376
        for ratio in ('auto', 'original', *RATIOS):
            run('window-' + ratio.replace(':', '-'), ratio, 144, True)
        for invalid in ('16:0', '9:16', '5:1', '16:9junk', 'screen', 'auto'):
            result = subprocess.run([str(args.runner.resolve()), '--headless', '--frames', '1', '--aspect', invalid],
                                    cwd=ROOT, env=env, capture_output=True, text=True, timeout=10)
            assert result.returncode != 0, invalid
    print('All typical ratios: full RAM, native pixels, PCM and counters identical; '
          'full-height centre consistent; 10:11 pixels, 30/144 Hz and SDL screen/auto paths pass; zero heap violations')


if __name__ == '__main__':
    main()
