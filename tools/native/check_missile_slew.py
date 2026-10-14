"""Compare missile speed ramps with actual original-update entries, unassisted.

The desktop probe replays each original whole-RAM update, then starts fine
updates from the identical entry. No demo checkpoints or second live model.
"""
import argparse
import json
from pathlib import Path
import subprocess
import tempfile

from analyze_records_error import read_probe, summarize
from check_demo_gameplay import ROOT, active, compress, integer


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('--probe', type=Path, required=True)
    parser.add_argument('--adf', type=Path, default=ROOT / 'local/media/fa18.adf')
    args = parser.parse_args()
    work = Path(tempfile.mkdtemp(prefix='missile-slew-', dir=ROOT / 'build'))
    report = {'demo_corrections': False, 'rates': {}}
    for rate in (50, 60):
        path = work / f'local-{rate}.jsonl'
        result = subprocess.run([str(args.probe.resolve()), str(args.adf.resolve()),
            str(work / f'pilot-{rate}'), str(rate), '305', str(path)],
            cwd=ROOT, capture_output=True, text=True, timeout=90)
        (work / f'local-{rate}.log').write_text(result.stdout + result.stderr)
        if path.exists():
            compress(path)
        assert result.returncode == 0, f'Original replay failed; retained in {work}'
        path = path.with_suffix('.jsonl.gz')
        _, cases, _, _ = read_probe(path)
        increments = set()
        for case in cases:
            before, source = case['cores']['before'], case['cores']['source']
            if case['slot'] == 1 and active(before) and active(source):
                increments.add(integer(source, 108) - integer(before, 108))
        assert 480 in increments and 0 in increments and any(0 < step < 480 for step in increments), \
            'Original missile acceleration, speed cap and final clamped step must be observed'
        metrics = summarize(path, work / f'analysis-{rate}', None)
        speed = metrics['actors']['missile']['speed_knots']
        velocity = {axis: metrics['actors']['missile'][f'velocity_{axis}_mps'] for axis in ('x','y','z')}
        assert speed['cases'] > 30 and speed['maximum_absolute_error'] <= 1 / 12, \
            f'{rate} Hz missile speed differs by more than one original speed unit: {speed}'
        assert all(value['cases']>30 and value['rms_error']<5 for value in velocity.values()), \
            f'{rate} Hz missile world-velocity damping regressed: {velocity}'
        for csv in (work / f'analysis-{rate}').glob('*.csv'):
            compress(csv)
        report['rates'][str(rate)] = {'speed_knots': speed, 'velocity_mps': velocity,
            'source_replay': metrics['source_replay']}
        print(f'{rate} Hz: missile speed RMS={speed["rms_error"]:.6g} knots, '
              f'max={speed["maximum_absolute_error"]:.6g}; original replay unchanged', flush=True)
    (work / 'qualification.json').write_text(json.dumps(report, indent=2) + '\n')
    print(f'Unassisted missile speed regression retained in {work}')
    return 0


if __name__ == '__main__':
    raise SystemExit(main())
