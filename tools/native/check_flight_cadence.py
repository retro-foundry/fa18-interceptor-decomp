"""Measure disk-demo travel against displayed knots and compare render rates."""
import argparse
import csv
import hashlib
import json
import math
import os
from pathlib import Path
import shutil
import struct
import subprocess
import tempfile

ROOT = Path(__file__).resolve().parents[2]


def travel_ratio(path,simulation_hz=0):
    with path.open() as file:
        header = json.loads(next(file))
        rows = [json.loads(line) for line in file]
    names = [field['name'] for field in header['fields']]
    rows = [row for row in rows if 'records' in row and row['frame'] > 600]
    distance = expected = seconds = 0.0
    samples = 0
    for first, second in zip(rows, rows[1:]):
        a = dict(zip(names, (int(value, 16) for value in first['fields'])))
        b = dict(zip(names, (int(value, 16) for value in second['fields'])))
        if not simulation_hz and a['game_tick'] == b['game_tick']:
            continue
        # The disk demo's active aircraft at slot 10. Reject scene placement
        # discontinuities rather than interpreting teleports as travel.
        before = bytes.fromhex(first['records'][10])
        after = bytes.fromhex(second['records'][10])
        if before[98] != after[98] or not (before[1] & after[1] & 0x40):
            continue
        positions = [struct.unpack('>iii',record[20:32]) for record in (before,after)]
        deltas = [y-x for x,y in zip(*positions)]
        step_meters = math.sqrt(sum(delta*delta for delta in deltas))*5/1024*.3048
        knots = int.from_bytes(before[110:112], 'big')/12
        elapsed = ((second['iteration']-first['iteration'])/simulation_hz if simulation_hz
                   else (second['frame']-first['frame'])/50)
        if not knots or step_meters > 200:
            continue
        distance += step_meters
        expected += knots*1852/3600*elapsed
        seconds += elapsed
        samples += 1
    assert samples > 100, 'Insufficient continuous disk-demo flight samples'
    return dict(samples=samples, seconds=seconds, meters=distance,
                speed_integral_meters=expected, travel_speed_ratio=distance/expected)


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('--runner', type=Path, required=True)
    args = parser.parse_args()
    work = Path(tempfile.mkdtemp(prefix='flight-cadence-', dir=ROOT/'build'))
    env = dict(os.environ, SDL_AUDIODRIVER='dummy', SDL_VIDEODRIVER='dummy')
    success = False
    try:
        def run(name, rate, fixed=True, interpolation=None, aspect=None):
            paths = {ext: work/f'{name}.{ext}' for ext in ('dat','ppm','wav','jsonl','memory.json')}
            command = [str(args.runner.resolve()), '--adf', str(ROOT/'local/media/fa18.adf'),
                       '--save-dir', str(work/name), '--demo', '--headless', '--frames', '1500',
                       '--demo-corrections', 'off',
                       '--timing', 'fixed' if fixed else 'original', '--render-hz', str(rate),
                       '--data-out', str(paths['dat']), '--ppm', str(paths['ppm']),
                       '--wav', str(paths['wav']), '--flight-trace', str(paths['jsonl']),
                       '--memory-report', str(paths['memory.json'])]
            if interpolation is not None:
                command += ['--interpolation', interpolation,
                            '--frame-times', str(work/f'{name}.csv')]
            if aspect:
                command += ['--aspect', aspect]
            result = subprocess.run(command, env=env, cwd=ROOT, check=True,
                                    capture_output=True, text=True, timeout=30)
            stats = json.loads(result.stdout)
            memory = json.loads(paths['memory.json'].read_text())
            assert memory['project_gameplay_heap_violations'] == memory['sdl_failures'] == 0
            assert stats['voice_ticks'] == 1500 and stats['sample_frames'] == 1440000
            hashes = [hashlib.sha256(paths[ext].read_bytes()).hexdigest()
                      for ext in ('dat','ppm','wav','jsonl')]
            if fixed:
                assert stats['simulation_hz'] == 60
                assert stats['interpolation_enabled'] == (interpolation != 'off')
                assert stats['simulation_steps'] > 1000 and stats['simulation_us'] == 30000000
            if interpolation == 'off':
                with (work/f'{name}.csv').open(newline='') as file:
                    assert all(int(row['interpolated']) == 0 for row in csv.DictReader(file))
            return stats,hashes,travel_ratio(paths['jsonl'],60 if fixed else 0)

        calibrated = run('fixed-60',60)
        legacy = run('original',60,False)
        report = {'fixed':calibrated[2], 'legacy':legacy[2]}
        (work/'measurement.json').write_text(json.dumps(report,indent=2)+'\n')
        assert .98 < calibrated[2]['travel_speed_ratio'] < 1.02, report
        assert legacy[2]['travel_speed_ratio'] > 1.9, report
        assert calibrated[0]['scene_frames'] >= calibrated[0]['simulation_steps']
        for rate in (120,144):
            actual = run(f'fixed-{rate}',rate)
            assert actual == calibrated, f'Gameplay/PCM/flight trace changed at {rate} Hz'
        assert run('explicit-on',144,interpolation='on') == calibrated
        for name,rate,aspect in (('unblended-60',60,None),
                                ('unblended-144',144,None),
                                ('unblended-wide-144',144,'16:9')):
            stats,hashes,travel=run(name,rate,interpolation='off',aspect=aspect)
            stats['interpolation_enabled']=True
            assert (stats,hashes,travel) == calibrated, f'Interpolation option changed gameplay: {name}'
        for arguments in (['--interpolation','invalid'],['--interpolation']):
            invalid=subprocess.run([str(args.runner.resolve()),*arguments],cwd=ROOT,env=env,
                                   capture_output=True,text=True,timeout=10)
            assert invalid.returncode != 0 and ('Interpolation must be on or off' in invalid.stderr
                or 'Unknown/incomplete option: --interpolation' in invalid.stderr)
        print(json.dumps(report,sort_keys=True))
        print('Flight distance matches knots; complete state/PCM/trace agree at 60/120/144 Hz; '
              'interpolation on/off, widescreen, PAL audio and upfront allocation checks pass')
        success = True
    finally:
        if success:
            shutil.rmtree(work)
        else:
            print(f'Cadence failure retained in {work}')


if __name__ == '__main__':
    main()
