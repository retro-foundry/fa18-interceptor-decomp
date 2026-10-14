"""Inspect original and fine control/speed/matrix/root/query calls.

Read-only desktop evidence. Report contact transitions explicitly, including
cases excluded from stable-mode RMS comparisons. No fitted clock or feedback.
"""
import argparse
import csv
import hashlib
import json
from collections import Counter
from pathlib import Path

from analyze_records_error import ACTORS, read_probe
from check_demo_gameplay import ground, integer
from compare_demo_telemetry import values

STAGES = ('controls', 'speed', 'matrix', 'root', 'query')


def state(core):
    result = values(core)
    result.update(ground=ground(core), support=core[4] & 0xc0,
                  support_height=integer(core, 78, signed=True),
                  pitch_response=integer(core, 86, signed=True),
                  yaw_response=integer(core, 88, signed=True),
                  roll_response=integer(core, 90, signed=True))
    return result


def analyze(path, output):
    header, cases, live, finish = read_probe(path)
    if not header.get('capture_stages'):
        raise ValueError('Capture has no ordered flight stages; run the probe with stages')
    output.mkdir(parents=True, exist_ok=True)
    departures, supports, coverage = [], [], Counter()
    ground_queries, ground_query_errors = Counter(), []
    fields = list(state(cases[0]['cores']['before']))
    with (output / 'stages.csv').open('w', newline='', encoding='utf-8') as stream:
        writer = csv.writer(stream)
        writer.writerow(['sample', 'pal_tick', 'actor', 'step', 'source_quanta', 'stage', 'boundary',
                         'query_x', 'query_y', 'query_z', *fields])
        for row in cases:
            stages = row.get('stages')
            if not isinstance(stages, list) or row.get('stage_count') != len(stages):
                raise ValueError('Missing ordered stage snapshots')
            seen, ground_changes, support_changes = set(), [], []
            for snapshot in stages:
                step, stage = snapshot['step'], snapshot['stage']
                if not isinstance(step, int) or not 0 <= step <= row['steps'] or stage not in range(len(STAGES)):
                    raise ValueError('Invalid stage or fine step')
                if (step, stage) in seen:
                    raise ValueError('Duplicate ordered stage snapshot')
                seen.add((step, stage))
                before, after = (bytes.fromhex(snapshot[key]) for key in ('before', 'after'))
                if len(before) != 164 or len(after) != 164:
                    raise ValueError('Incomplete stage actor core')
                a, b = state(before), state(after)
                query_point = snapshot.get('point', ['', '', ''])
                if stage == 4 and (len(query_point) != 3 or any(type(v) is not int or not -2147483648 <= v <= 2147483647 for v in query_point)):
                    raise ValueError('Incomplete query input point')
                actor = ACTORS[row['slot']]
                coverage[actor, STAGES[stage], 'original' if step == 0 else 'fine'] += 1
                if stage == 4 and ground(before) and integer(before, 66, 4, signed=True) == 0:
                    model = 'original' if step == 0 else 'fine'
                    ground_queries[actor, model] += 1
                    height = integer(before, 24, 4, signed=True)
                    if query_point[1] != height:
                        ground_query_errors.append({'sample': row['sample'], 'pal_tick': row['tick'],
                                                    'actor': actor, 'step': step, 'model': model,
                                                    'actor_y': height, 'query_y': query_point[1]})
                for boundary, point in (('before', a), ('after', b)):
                    writer.writerow([row['sample'], row['tick'], actor, step,
                                     1 if step == 0 else step * row['numerator'] / row['denominator'],
                                     STAGES[stage], boundary, *query_point,
                                     *(point[field] for field in fields)])
                change = {'step': step, 'stage': STAGES[stage], 'before': a, 'after': b}
                if stage == 4:
                    change['query_point'] = query_point
                if a['ground'] != b['ground']:
                    ground_changes.append(change)
                if a['support'] != b['support']:
                    support_changes.append(change)
            identity = {'sample': row['sample'], 'pal_tick': row['tick'], 'actor': ACTORS[row['slot']]}
            if ground_changes:
                departures.append(dict(identity, transitions=ground_changes))
            if support_changes:
                supports.append(dict(identity, transitions=support_changes))
    report = {'format': 'FA18_ORDERED_FLIGHT_STAGES_V1', 'rate': header['rate'],
              'capture_sha256': hashlib.sha256(path.read_bytes()).hexdigest(),
              'source_replay': finish, 'scope': 'identical source entry; fresh fine accumulators; not cumulative qualification',
              'coverage': [{'actor': actor, 'stage': stage, 'model': model, 'snapshots': count}
                           for (actor, stage, model), count in sorted(coverage.items())],
              'ground_query': {'passed': not ground_query_errors,
                               'checked': [{'actor': actor, 'model': model, 'queries': count}
                                           for (actor, model), count in sorted(ground_queries.items())],
                               'violations': len(ground_query_errors), 'first_violations': ground_query_errors[:16]},
              'ground_transitions': departures, 'support_transitions': supports}
    (output / 'stages.json').write_text(json.dumps(report, indent=2) + '\n', encoding='utf-8')
    return report


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('probe', type=Path)
    parser.add_argument('--output', required=True, type=Path)
    parser.add_argument('--check-ground-query', action='store_true',
                        help='Fail if a grounded actor with zero vertical rate has a displaced query Y')
    args = parser.parse_args()
    try:
        report = analyze(args.probe, args.output)
    except (ValueError, KeyError, OSError) as error:
        parser.exit(1, f'Ordered flight stage analysis failed: {error}\n')
    print(f"{report['rate']} Hz: {report['source_replay']['cases']} original updates reproduced; "
          f"{len(report['ground_transitions'])} contact cases, {len(report['support_transitions'])} support cases")
    if args.check_ground_query and (not report['ground_query']['checked'] or not report['ground_query']['passed']):
        print(f"Ground query contract failed: {report['ground_query']['violations']} displaced zero-rate queries")
        return 1
    return 0


if __name__ == '__main__':
    raise SystemExit(main())
