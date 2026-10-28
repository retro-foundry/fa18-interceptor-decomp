"""Qualify the explicitly assisted desktop demo at all supported step rates.

The source runs separately and supplies comparison evidence only. Playback uses
the compiled checkpoint table, never a second live simulation. Keep the strict
unassisted comparison in check_demo_gameplay.py separate from this acceptance.
"""
import argparse
import hashlib
import json
import math
from pathlib import Path
import tempfile
from check_demo_gameplay import (ROOT, active, damage, integer, compress, lines, load,
                                recorded_checkpoints, run, summarize, verify_desktop)


def missile_motion(reference, current, path):
    """Known held-input endpoints and directly observed corrective movement.

    Fine sample N ends immediately before source input N+1. No fitted time
    offset, interpolated outcomes or simulation state writes enter this check.
    """
    source = recorded_checkpoints(reference)
    errors, angles = [], []
    metres = 5 * .3048 / 1024  # C3201A position-to-feet scale.
    for sample, row in recorded_checkpoints(current).items():
        if sample + 1 not in source:
            continue
        a, b = source[sample + 1]['core'][1], row['core'][1]
        if not (active(a) and active(b)) or damage(a) or damage(b):
            continue
        errors.append(math.dist([integer(a, at, 4, True) for at in (20, 24, 28)],
                                [integer(b, at, 4, True) for at in (20, 24, 28)]) * metres)
        angles.append([((integer(b, at) - integer(a, at) + 14400) % 28800 - 14400) / 80
                       for at in (102, 104, 106)])
    steps = [row for row in lines(path) if row.get('demo_correction_step') and row['actor'] == 1]
    changes = [math.dist(a['delta'][:3], b['delta'][:3]) * metres for a, b in zip(steps, steps[1:])
               if b['physics_step'] == a['physics_step'] + 1]
    if not errors or not changes:
        raise ValueError('Missing missile endpoints or directly observed correction steps')
    # Measure the complete motion, not just assistance writes. A source-phase
    # wrap used to reverse the attitude target for one frame; endpoint errors
    # and a successful missile hit both missed that visible oscillation.
    moving = [row for row in current['rows']
              if active(row['core'][1]) and not damage(row['core'][1])]
    turning_changes = []
    for a, b, c in zip(moving, moving[1:], moving[2:]):
        if c['physics_step'] - a['physics_step'] != 2:
            continue
        def turn(x, y, at):
            return (integer(y['core'][1], at) - integer(x['core'][1], at) + 14400) % 28800 - 14400
        turning_changes.append(max(abs(turn(b, c, at) - turn(a, b, at)) / 80
                                   for at in (102, 104, 106)))
    midpoint_cases, midpoint_failures, cuts = 0, [], []
    for row in lines(path):
        if not row.get('demo_missile_presentation'):
            continue
        if not row['span_us']:
            cuts.append(row['physics_step'])
            continue
        a, b, rendered = map(bytes.fromhex, row['poses'])
        alpha = (row['span_us'] // 2) * 65536 // row['span_us']
        for at in (20, 24, 28, 102, 104, 106):
            size = 4 if at < 32 else 2
            previous, current_value, actual = (integer(core, at, size, at < 32)
                                              for core in (a, b, rendered))
            difference = current_value - previous
            if size == 2:
                difference = (difference + 14400) % 28800 - 14400
            fraction = abs(difference) * alpha // 65536
            expected = previous + (-fraction if difference < 0 else fraction)
            if size == 2:
                expected %= 28800
            error = actual - expected
            if size == 2:
                error = (error + 14400) % 28800 - 14400
            if abs(error) > 1:
                midpoint_failures.append(dict(step=row['physics_step'], field=at, error=error))
        midpoint_cases += 1
    if not turning_changes or not midpoint_cases:
        raise ValueError('Missing complete missile motion or rendered midpoint evidence')
    return dict(endpoint_cases=len(errors), position_peak_metres=max(errors),
        position_rms_metres=math.sqrt(sum(x*x for x in errors) / len(errors)),
        angle_peak_degrees=[max(abs(row[i]) for row in angles) for i in range(3)],
        correction_step_peak_metres=max(math.dist(row['delta'][:3], (0, 0, 0)) * metres for row in steps),
        correction_change_peak_metres=max(changes),
        turning_change_peak_degrees=max(turning_changes),
        turning_change_rms_degrees=math.sqrt(sum(x*x for x in turning_changes) / len(turning_changes)),
        rendered_midpoint_cases=midpoint_cases, rendered_midpoint_failures=midpoint_failures,
        presentation_cuts=cuts)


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


def current_time_poses(reference, current, path):
    """Independent rational-time oracle for every corrected demo actor.

    Compare published poses with the two actual original-tick states, never
    with a held past endpoint or just with the correction's reported target.
    """
    source = recorded_checkpoints(reference)
    fine = {row['physics_step']: row for row in current['rows']}
    slots, fields = (0, 1, 10), (20, 24, 28, 102, 104, 106)
    counts, peaks, previous = [0, 0, 0], [[0]*6 for _ in slots], [None]*3
    failures, published, images, birth_cases = [], 0, [0, 0, 0], 0
    for row in lines(path):
        if row.get('demo_pose_presentation'):
            alpha = (row['span_us']//2)*65536//row['span_us']
            a, b, image = row['poses']
            for actor, slot in enumerate(slots):
                if not row['mask'] & (1 << slot):
                    continue
                for lane in range(6):
                    difference = b[actor][lane]-a[actor][lane]
                    if lane >= 3:
                        difference = (difference+14400) % 28800-14400
                    part = abs(difference)*alpha//65536
                    expected = a[actor][lane]+(-part if difference < 0 else part)
                    error = image[actor][lane]-expected
                    if lane >= 3:
                        error = (error+14400) % 28800-14400
                    if abs(error)>1:
                        failures.append(dict(actor=actor, step=row['physics_step'], lane=lane, reason='rendered midpoint skipped interpolation'))
                images[actor] += 1
            continue
        if not row.get('demo_correction_step'):
            continue
        actor, sample, phase, denominator = (row[k] for k in
            ('actor', 'reference_input', 'phase', 'reference_denominator'))
        numerator = 1 if denominator == 7 else 3704 if current['header']['rate'] == 60 else 7408
        if phase != (row['physics_step']*numerator) % denominator:
            failures.append(dict(actor=actor, step=row['physics_step'], reason='reference phase is not current simulation time'))
        a, b = source[sample]['core'][slots[actor]], source[sample+1]['core'][slots[actor]]
        birth = actor==1 and not active(a) and active(b)
        birth_cases += birth
        expected = []
        for lane, at in enumerate(fields):
            size = 4 if lane < 3 else 2
            x, y = integer(a, at, size, lane < 3), integer(b, at, size, lane < 3)
            if birth:
                parent_a, parent_b = source[sample]['core'][0], source[sample+1]['core'][0]
                x = integer(parent_a,at,size,lane<3)
                if lane<3:
                    x += y-integer(parent_b,at,size,True)
            difference = y-x if lane < 3 else (y-x+14400) % 28800-14400
            part = abs(difference)*phase//denominator
            value = x+(-part if difference < 0 else part)
            expected.append(value if lane < 3 else value % 28800)
            error = row['actual'][lane]-expected[-1]
            if lane >= 3:
                error = (error+14400) % 28800-14400
            peaks[actor][lane] = max(peaks[actor][lane], abs(error))
            if abs(error) > (4 if lane < 3 else 1):
                failures.append(dict(actor=actor, step=row['physics_step'], lane=lane, error=error))
        stamp = (sample-1)*denominator+phase
        if previous[actor] and stamp <= previous[actor][0]:
            failures.append(dict(actor=actor, step=row['physics_step'], reason='reference time reversed or held'))
        previous[actor] = (stamp, row['actual'])
        next_row = fine.get(row['physics_step']+1)
        if next_row:
            core = next_row['core'][slots[actor]]
            actual = [integer(core, at, 4 if i < 3 else 2, i < 3) for i, at in enumerate(fields)]
            if actual != row['actual']:
                failures.append(dict(actor=actor, step=row['physics_step'], reason='published pose overwritten after assistance'))
            published += 1
        counts[actor] += 1
    return dict(passed=not failures and min(counts) >= 200 and min(images) >= 200 and birth_cases>=5, actor_cases=counts,
                missile_launch_pose_cases=birth_cases,
                rendered_actor_midpoints=images,
                maximum_error_fixed_units=peaks, published_pose_cases=published,
                failures=failures, scope='all three actors at the current fine time, independent original-tick interpolation')


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('--runner', type=Path, required=True)
    parser.add_argument('--desktop', type=Path, required=True)
    parser.add_argument('--reference-runner', type=Path,
                        help='Pinned pre-merge demo observer for an independent calibrated reference')
    parser.add_argument('--adf', type=Path, default=ROOT/'local/media/fa18.adf')
    parser.add_argument('--output', type=Path, default=ROOT/'build/desktop-assisted-demo')
    args = parser.parse_args()
    work = args.output.resolve();work.mkdir(parents=True, exist_ok=True)
    source = work/'original.jsonl'
    saves = Path(tempfile.mkdtemp(prefix='original-saves-', dir=work))
    reference_runner=(args.reference_runner or args.runner).resolve()
    run([str(reference_runner), str(args.adf.resolve()), str(saves), 'legacy', '305', str(source)],
        work/'original.log')
    reference = load(source);compress(source)
    report = {'desktop_only': True, 'second_runtime_simulation': False, 'rates': {},
              'reference_runner_sha256':hashlib.sha256(reference_runner.read_bytes()).hexdigest(),
              'runner_sha256':hashlib.sha256(args.runner.read_bytes()).hexdigest()}
    for rate in ('50', '60', 'x7'):
        path = work/f'assisted-{rate}.jsonl'
        saves = Path(tempfile.mkdtemp(prefix=f'{rate}-saves-', dir=work))
        run([str(args.runner.resolve()), str(args.adf.resolve()), str(saves), rate, '305', str(path), 'correct', '1'],
            work/f'assisted-{rate}.log')
        current = load(path);result = qualify(reference, current)
        motion = missile_motion(reference, current, path)
        result['missile_motion'] = motion
        result['current_time_poses'] = current_time_poses(reference, current, path)
        if not result['current_time_poses']['passed']:
            result['failures'].append('Current-time pose interpolation or publication failed')
        # Guard the improved playback against large trajectory/step regressions
        # independently of successful hit/landing outcomes.
        if (motion['endpoint_cases'] < 30 or motion['position_peak_metres'] > 20 or
            max(motion['angle_peak_degrees']) > 6 or motion['correction_step_peak_metres'] > 3):
            result['failures'].append('Missile trajectory/correction movement exceeds its qualified bounds')
        if (motion['turning_change_rms_degrees'] > .55 or motion['rendered_midpoint_cases'] < 200 or
            motion['rendered_midpoint_failures']):
            result['failures'].append('Missile attitude jitter or rendered interpolation regressed')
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
