"""Measure an uncorrected missile against original poses at the current time.

The desktop natural-missile trace guides aircraft poses only. Missile velocity,
attitude, position, guidance, lifetime and collision all remain simulated.
This isolates aircraft trajectory drift, not their uncorrected launch speed.
"""
import argparse
import hashlib
import json
import math
from pathlib import Path

from check_demo_gameplay import active, integer, lines, load, recorded_checkpoints, summarize


def measure(reference, path):
    current = load(path)
    assert current['header'].get('demo_correction_actor_mask') == 5
    assert not any(r.get('demo_correction_step') and r['actor'] == 1 for r in lines(path))
    assert current['finish']['violations'] == 0 and not current['finish']['failed']
    rate = current['header']['rate']
    assert rate in (50, 60)
    numerator, denominator = (7408, 51435) if rate == 50 else (3704, 30861)
    checkpoints = recorded_checkpoints(reference)
    errors = {key: [] for key in ('position_metres', 'pitch_deg', 'yaw_deg', 'roll_deg', 'speed_knots')}
    for row in current['rows']:
        sample = row['sample']
        if sample not in checkpoints or sample+1 not in checkpoints:
            continue
        a, b = (checkpoints[s]['core'][1] for s in (sample, sample+1))
        actual = row['core'][1]
        if not all(active(core) for core in (a, b, actual)):
            continue
        # Pre-input has advanced the fine clock but contains the last completed
        # physics pose. No fitted wall-time offset or held coarse endpoint.
        phase = ((row['physics_step']-1)*numerator) % denominator
        position = []
        for at in (20, 24, 28):
            old, new = integer(a, at, 4, True), integer(b, at, 4, True)
            expected = old+(new-old)*phase/denominator
            position.append(integer(actual, at, 4, True)-expected)
        errors['position_metres'].append(math.sqrt(sum(v*v for v in position))*381/256000)
        for name, at in zip(('pitch_deg', 'yaw_deg', 'roll_deg'), (102, 104, 106)):
            old, new = integer(a, at), integer(b, at)
            difference = (new-old+14400) % 28800-14400
            expected = old+difference*phase/denominator
            errors[name].append(((integer(actual, at)-expected+14400) % 28800-14400)/80)
        expected = integer(a,110)+(integer(b,110)-integer(a,110))*phase/denominator
        errors['speed_knots'].append((integer(actual,110)-expected)/12)
    metrics = {name: dict(cases=len(values), rms=math.sqrt(sum(v*v for v in values)/len(values)),
                         peak=max(map(abs,values))) for name, values in errors.items()}
    assert metrics['position_metres']['cases']>=200
    original, _ = summarize(reference)
    result, _ = summarize(current)
    source_hit = original['events']['enemy_hit'][0]['sample']
    actual_hit = result['events'].get('enemy_hit', [])
    passed = (bool(actual_hit) and abs(actual_hit[0]['sample']-source_hit)<=3 and
              metrics['position_metres']['peak']<100)
    return dict(passed=passed, rate=rate, missile_pose_corrections=False,
                original_hit_sample=source_hit, actual_hit=actual_hit,
                current_time_errors=metrics, trace_sha256=hashlib.sha256(path.read_bytes()).hexdigest(),
                scope='original aircraft pose inputs; unassisted missile, including inherited live launch speed')


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('--reference', type=Path, required=True)
    parser.add_argument('--current', type=Path, required=True)
    parser.add_argument('--output', type=Path, required=True)
    args = parser.parse_args()
    result = measure(load(args.reference), args.current)
    args.output.parent.mkdir(parents=True, exist_ok=True)
    args.output.write_text(json.dumps(result, indent=2)+'\n')
    print(json.dumps(result, indent=2))
    return 0 if result['passed'] else 1


if __name__ == '__main__':
    raise SystemExit(main())
