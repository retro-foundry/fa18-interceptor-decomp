"""Check playable cadence selectors and the PAL raster's 4:3 presentation."""
import argparse
import hashlib
import json
import math
import os
from pathlib import Path
import subprocess
import tempfile

ROOT = Path(__file__).resolve().parents[2]


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('--runner', type=Path, required=True)
    args = parser.parse_args()
    env = dict(os.environ, SDL_AUDIODRIVER='dummy', SDL_VIDEODRIVER='dummy')
    runner = str(args.runner.resolve())
    with tempfile.TemporaryDirectory(prefix='cli-modes-', dir=ROOT / 'build') as directory:
        work = Path(directory)

        def run(name, rate, aspect='amiga', render=60, explicit=False, window=False):
            command = [runner, '--adf', str(ROOT / 'local/media/fa18.adf'),
                       '--save-dir', str(work / name), '--demo', '--frames',
                       '10' if window else '1500', '--simulation-hz', rate,
                       '--aspect', aspect, '--render-hz', str(render),
                       '--data-out', str(work / f'{name}.dat'),
                       '--ppm', str(work / f'{name}.ppm'),
                       '--presentation-ppm', str(work / f'{name}.display.ppm'),
                       '--memory-report', str(work / f'{name}.memory.json')]
            command += ['--hidden'] if window else ['--headless']
            if explicit:
                command += ['--timing', 'fixed']
            result = subprocess.run(command, cwd=ROOT, env=env, text=True,
                                    capture_output=True, check=True, timeout=45)
            stats = json.loads(result.stdout)
            memory = json.loads((work / f'{name}.memory.json').read_text())
            assert memory['project_gameplay_heap_violations'] == memory['sdl_failures'] == 0
            assert memory['display_width'] == 320 and memory['display_height'] == 256
            assert memory['display_pixel_aspect'] == ([16, 15] if aspect == 'amiga' else [1, 1])
            assert stats['simulation_us'] == (200000 if window else 30000000)
            assert stats['voice_ticks'] == stats['frames']
            assert stats['sample_frames'] == stats['frames'] * 960
            assert math.isclose(stats['simulation_hz'], 74080 / 10287 if rate == 'original' else int(rate))
            assert stats['interpolation_enabled']
            display = work / f'{name}.display.ppm'
            assert display.read_bytes().splitlines()[:2] == [b'P6', b'320 256']
            hashes = [hashlib.sha256((work / f'{name}.{suffix}').read_bytes()).hexdigest()
                      for suffix in ('dat', 'ppm', 'display.ppm')]
            return stats, hashes

        original, original_hashes = run('source', 'original', render=30)
        _, other_hashes = run('source-fast-display', 'original', render=120)
        assert original_hashes == other_hashes, 'Presentation pacing altered original cadence/state'
        _, square_hashes = run('source-square-pixels', 'original', aspect='original', render=30)
        assert original_hashes == square_hashes, '4:3 scaling altered game RAM or raster pixels'
        for rate in ('50', '60'):
            stats, hashes = run(f'rate-{rate}', rate)
            _, explicit_hashes = run(f'explicit-{rate}', rate, explicit=True)
            assert hashes == explicit_hashes, 'Implicit fixed timing changed the existing fine-rate path'
            assert stats['record_updates'] > 4 * original['record_updates']
        assert 100 < original['record_updates'] < 250
        run('window', 'original', window=True)
        rejected = subprocess.run([runner, '--simulation-hz', 'original', '--timing', 'original'],
                                  cwd=ROOT, env=env, text=True, capture_output=True)
        assert rejected.returncode != 0 and 'requires --timing fixed' in rejected.stderr
    print('Original/50/60 cadence, unchanged fine-rate paths, render independence, '
          '320x256 raster at 4:3, hidden SDL presentation and PAL audio clocks pass')


if __name__ == '__main__':
    main()
