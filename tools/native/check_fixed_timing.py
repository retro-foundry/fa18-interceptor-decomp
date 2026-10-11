"""Compare complete game RAM, final original pixels, PCM and counters across
independent render rates, including input, pause, view and control changes.
"""
import argparse
import csv
import hashlib
import json
import os
from pathlib import Path
from report_frame_times import report
import subprocess
import tempfile

ROOT = Path(__file__).resolve().parents[2]


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('--runner', type=Path, required=True)
    args = parser.parse_args()
    env = dict(os.environ, SDL_AUDIODRIVER='dummy', SDL_VIDEODRIVER='dummy')
    with tempfile.TemporaryDirectory(prefix='fixed-timing-', dir=ROOT / 'build') as directory:
        work = Path(directory)
        events = [(1800, 32, 2), (3000, 50, 2), (4100, 13, 2), (5000, 50, 2),
                  (5400, 49, 2), (6100, 13, 2), (6250, ord('='), 1750),
                  (6450, ord('p'), 2), (6550, ord('p'), 2),
                  (6700, 0x4000005a, 2), (6800, 0x40000060, 2),
                  (8100, ord('g'), 2), (8250, 13, 2), (8300, 32, 2),
                  (8400, ord('f'), 2), (8500, ord('c'), 2), (8700, 27, 2)]
        rows = sorted([(tick, key, down) for tick, key, hold in events
                       for tick, down in ((tick, 1), (tick + hold, 0))])
        replay = work / 'flight.e9k'
        replay.write_text('E9K_INPUT_V1\n' + ''.join(f'F {tick} K {key} 0 0 {down}\n'
                                                  for tick, key, down in rows))

        def run(name, fixed=False, rate=60, window=False):
            command = [str(args.runner.resolve()), '--adf', str(ROOT / 'local/media/fa18.adf'),
                       '--save-dir', str(work / name), '--frames', '12' if window else '9000',
                       '--timing', 'fixed' if fixed else 'original',
                       '--clock', 'pal', '--data-out', str(work / f'{name}.dat'),
                       '--ppm', str(work / f'{name}.ppm'), '--flight-trace', str(work / f'{name}.flight.jsonl'), '--wav', str(work / f'{name}.wav'),
                       '--memory-report', str(work / f'{name}.memory.json')]
            command += ['--hidden'] if window else ['--headless', '--replay', str(replay)]
            if rate is not None:
                command += ['--render-hz', str(rate)]
            if fixed:
                command += ['--frame-times', str(work / f'{name}.csv')]
            result = subprocess.run(command, cwd=ROOT, env=env, capture_output=True, text=True,
                                    timeout=90, check=True)
            stats = json.loads(result.stdout)
            memory = json.loads((work / f'{name}.memory.json').read_text())
            assert memory['project_gameplay_heap_violations'] == memory['sdl_failures'] == 0
            digests = {suffix: hashlib.sha256((work / f'{name}.{suffix}').read_bytes()).hexdigest()
                       for suffix in ('dat', 'ppm', 'wav', 'flight.jsonl')}
            return stats, digests

        baseline = run('fixed-reference', True)
        assert baseline[0]['hud_frames'] > 100
        for rate in (30, 60, 144):
            actual = run(f'fixed-{rate}', True, rate)
            assert actual == baseline, (rate, actual, baseline)
            timing = report(work / f'fixed-{rate}.csv', 1000000 / rate)
            assert timing['all']['frames'] >= rate * 179
            with (work / f'fixed-{rate}.csv').open(newline='') as file:
                timing_rows = list(csv.DictReader(file))
            assert any(int(row['interpolated']) for row in timing_rows)
            assert int(timing_rows[-1]['fixed_steps']) == 10800
        # Exercise real SDL presentation/audio and no-tick display frames.
        for rate in (None, 60, 120, 144, 0):
            stats, _ = run(f'window-{rate}', True, rate, True)
            with (work / f'window-{rate}.csv').open(newline='') as file:
                frames = list(csv.DictReader(file))
            assert stats['frames'] == 12 and stats['audio_device']
            assert len(frames) > stats['frames'] and all(int(row['presented']) for row in frames)
            assert sum(int(row['scene_updated']) for row in frames) == stats['scene_frames']
            # SDL dummy reports unknown refresh, so automatic mode selects 60.
            assert {int(row['render_hz']) for row in frames} == {60 if rate is None else rate}
    print('30/60/144 Hz: complete flight RAM, original pixels, PCM and counters identical; '
          'automatic/60/120/144/uncapped SDL presentation pass; zero gameplay allocations')


if __name__ == '__main__':
    main()
