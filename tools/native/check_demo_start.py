"""Focused CLI check for direct disk-recorded demo startup and render isolation."""
import argparse
import hashlib
import json
import os
from pathlib import Path
import subprocess
import tempfile

ROOT = Path(__file__).resolve().parents[2]


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('--runner', type=Path, required=True)
    args = parser.parse_args()
    disk = ROOT / 'local/media/fa18.adf'
    original_disk = hashlib.sha256(disk.read_bytes()).digest()
    env = dict(os.environ, SDL_AUDIODRIVER='dummy', SDL_VIDEODRIVER='dummy')
    with tempfile.TemporaryDirectory(prefix='demo-start-', dir=ROOT / 'build') as directory:
        work = Path(directory)

        def run(name, frames, options):
            command = [str(args.runner.resolve()), '--adf', str(disk),
                       '--save-dir', str(work / name), '--frames', str(frames),
                       '--memory-report', str(work / f'{name}.json'),
                       '--data-out', str(work / f'{name}.dat'),
                       '--ppm', str(work / f'{name}.ppm'), '--wav', str(work / f'{name}.wav')]
            result = subprocess.run(command + options, cwd=ROOT, env=env,
                                    capture_output=True, text=True, timeout=30, check=True)
            stats = json.loads(result.stdout)
            memory = json.loads((work / f'{name}.json').read_text())
            assert memory['project_gameplay_heap_violations'] == memory['sdl_failures'] == 0
            digests = [hashlib.sha256((work / f'{name}.{suffix}').read_bytes()).digest()
                       for suffix in ('dat', 'ppm', 'wav')]
            return stats, digests

        normal, _ = run('normal', 1, ['--headless'])
        assert normal['screen'] == 'splash' and normal['scene_frames'] == 0
        first, _ = run('first', 1, ['--demo', '--headless'])
        assert first['screen'] == 'scene-setup' and first['mode'] == 3
        assert first['scene_frames'] == 1 and first['scene_selected'] and first['input_events'] == 0
        data = (work / 'first.dat').read_bytes()
        assert data[0x80000 + 0xc4584b - 0xc00000] == 3  # RECORDER_MODE: disk playback.
        original = run('original', 1500, ['--demo', '--headless'])
        assert original[0]['hud_frames'] > 20
        fixed_reference = run('fixed-reference', 1500, ['--demo', '--headless', '--timing', 'fixed'])
        assert fixed_reference[0]['scene_frames'] < original[0]['scene_frames'] * .6
        fixed = run('fixed', 1500, ['--demo', '--headless', '--timing', 'fixed',
                                  '--render-hz', '120', '--aspect', '16:9'])
        assert fixed == fixed_reference, 'Demo RAM, original pixels, PCM or counters depend on render rate'
        window, _ = run('window', 12, ['--demo', '--hidden'])
        assert window['audio_device'] and window['scene_frames'] > 0
    assert hashlib.sha256(disk.read_bytes()).digest() == original_disk
    print('--demo draws the disk-recorded flight on its first tick; normal startup unchanged; '
          '30 seconds of calibrated gameplay agree at 60/120 Hz; SDL/audio and allocation checks pass')


if __name__ == '__main__':
    main()
