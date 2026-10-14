"""Qualify the explicitly assisted desktop demo at all supported step rates.

The source runs separately and supplies comparison evidence only. Playback uses
the compiled checkpoint table, never a second live simulation. Keep the strict
unassisted comparison in check_demo_gameplay.py separate from this acceptance.
"""
import argparse
import hashlib
import json
from pathlib import Path
import tempfile
from check_demo_gameplay import ROOT, compress, lines, load, run, summarize, verify_desktop


def qualify(reference, current):
    original, _ = summarize(reference)
    actual, _ = summarize(current)
    failures = []
    # One checkpoint spans three original inputs, approximately 0.417 seconds.
    # The user explicitly accepts small demo deviations; outcomes still matter.
    tolerance = 3
    required = ('takeoff', 'missile_launch', 'missile_removed', 'enemy_hit',
                'enemy_removed', 'touchdown', 'landing_stop', 'recording_end')
    if not current['header'].get('demo_assisted'):
        failures.append('Trace does not identify assisted playback')
    for name in required:
        a, b = original['events'].get(name, []), actual['events'].get(name, [])
        if len(a) != 1 or len(b) != 1:
            failures.append(f'{name}: expected one complete source/current event')
        elif abs(a[0]['sample'] - b[0]['sample']) > tolerance:
            failures.append(f'{name}: shift exceeds the checkpoint interval')
    for name in ('player_damage', 'player_removed'):
        if actual['events'].get(name):
            failures.append(f'Demo unexpectedly has {name}')
    if actual['last_sample'] != 2045 or not current['ending']:
        failures.append('Recording does not reach its sentinel')
    if not actual['finish']['player_active'] or actual['finish']['violations']:
        failures.append('Player survival/allocation check failed')
    if actual['invalid_angles']:
        failures.append('Active actor has an invalid orientation')
    if current['ending'] and current['finish']['us'] - current['ending']['demo_end_us'] < 10000000:
        failures.append('Post-recording scene was not observed for ten seconds')
    return {'passed': not failures, 'failures': failures,
            'scope': 'intentionally assisted recorded demo, not exact original trajectory parity',
            'event_tolerance_input_samples': tolerance,
            'original_events': original['events'], 'current_events': actual['events'],
            'current_finish': actual['finish']}


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('--runner', type=Path, required=True)
    parser.add_argument('--desktop', type=Path, required=True)
    parser.add_argument('--adf', type=Path, default=ROOT/'local/media/fa18.adf')
    parser.add_argument('--output', type=Path, default=ROOT/'build/desktop-assisted-demo')
    args = parser.parse_args()
    work = args.output.resolve();work.mkdir(parents=True, exist_ok=True)
    source = work/'original.jsonl'
    saves = Path(tempfile.mkdtemp(prefix='original-saves-', dir=work))
    run([str(args.runner.resolve()), str(args.adf.resolve()), str(saves), 'legacy', '305', str(source)],
        work/'original.log')
    reference = load(source);compress(source)
    report = {'desktop_only': True, 'second_runtime_simulation': False, 'rates': {}}
    for rate in ('50', '60', 'x7'):
        path = work/f'assisted-{rate}.jsonl'
        saves = Path(tempfile.mkdtemp(prefix=f'{rate}-saves-', dir=work))
        run([str(args.runner.resolve()), str(args.adf.resolve()), str(saves), rate, '305', str(path), 'correct', '1'],
            work/f'assisted-{rate}.log')
        current = load(path);result = qualify(reference, current)
        correction = next(row for row in lines(path) if row.get('demo_corrections'))
        result['corrections'] = correction
        if not correction['checkpoints'] or not correction['actor_frames']:
            result['failures'].append('No checkpoint corrections were applied')
        result['desktop_identity'] = verify_desktop(args.desktop.resolve(), args.adf.resolve(), work,
            f'assisted-{rate}', current, 'fixed', ('--simulation-hz', rate))
        if not result['desktop_identity']['passed'] or not result['desktop_identity']['interpolation_enabled']:
            result['failures'].append('Standalone desktop/presentation differs')
        result['passed'] = not result['failures']
        result['trace_sha256'] = hashlib.sha256(path.read_bytes()).hexdigest()
        report['rates'][rate] = result;compress(path)
        print(f'{rate}: assisted demo passed={result["passed"]}; {result["failures"]}', flush=True)
    report['passed'] = all(r['passed'] for r in report['rates'].values())
    (work/'qualification.json').write_text(json.dumps(report, indent=2)+'\n')
    return int(not report['passed'])


if __name__ == '__main__':
    raise SystemExit(main())
