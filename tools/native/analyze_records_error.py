"""Measure a source update against fine updates from the identical live entry.

Desktop diagnostic only. No fitting, reference guidance or simulation writes.
The numerical endpoint estimate uses the known timestep fraction; event and
mode transitions are reported separately rather than interpolated into flight.
This local comparison does not replace the complete demo qualification.
"""
import argparse
import csv
import gzip
import hashlib
import json
import math
from collections import defaultdict
from pathlib import Path

from check_demo_gameplay import active, damage, ground, integer, load
from compare_demo_telemetry import values

ACTORS = {0: 'player', 1: 'missile', 10: 'enemy'}
LIMIT = 512 * 1024 * 1024


def read_probe(path):
    opener = gzip.open if path.suffix == '.gz' else open
    cases, live, finish, total = [], [], None, 0
    with opener(path, 'rt', encoding='utf-8') as stream:
        header = json.loads(next(stream))
        if header.get('format') != 'FA18_RECORDS_ERROR_V1' or header.get('boundary') != 'C1C63E/C22C80':
            raise ValueError('Expected complete-flight-update probe at C1C63E/C22C80')
        source_x7 = header.get('timing') == 'x7'
        if source_x7:
            if header.get('source_substeps') != 7 or header.get('rate') != 518560 / 10287:
                raise ValueError('Expected the exact seven-step source clock')
        elif header.get('rate') not in (50, 60):
            raise ValueError('Expected a 50, 60 Hz or source-x7 probe')
        for line in stream:
            total += len(line)
            if total > LIMIT:
                raise ValueError('Probe exceeds the diagnostic capture budget')
            row = json.loads(line)
            if finish is not None:
                raise ValueError('Data follows the completion record')
            if row.get('finished'):
                finish = row
            elif row.get('live'):
                live.append(row)
            else:
                if row.get('slot') not in ACTORS:
                    raise ValueError('Unexpected actor slot')
                row['cores'] = {key: bytes.fromhex(row[key]) for key in ('before', 'source', 'lower', 'upper')}
                if any(len(record) != 164 for record in row['cores'].values()):
                    raise ValueError('Incomplete actor core')
                if not (row['steps'] - 1) * row['numerator'] < row['denominator'] <= row['steps'] * row['numerator']:
                    raise ValueError('Fine states do not bracket the source endpoint')
                if source_x7 and (row['numerator'], row['denominator'], row['steps']) != (1, 7, 7):
                    raise ValueError('Source-x7 case must contain exactly seven equal fine steps')
                cases.append(row)
    if not finish or not finish.get('cases') or finish.get('source_replay_errors') != 0 or finish.get('violations') != 0:
        raise ValueError('Source replay is incomplete or differs from the live original update')
    groups = defaultdict(list)
    for row in cases:
        groups[row['tick']].append(row['slot'])
    if len(groups) != finish['cases'] or any(sorted(slots) != sorted(ACTORS) for slots in groups.values()):
        raise ValueError('Missing or duplicated actor cases')
    return header, cases, live, finish


def mode(record):
    # Do not average through births, deaths, damage or contact transitions.
    return active(record), damage(record), ground(record), bool(integer(record, 2) & 0x1000), record[98], record[5]


def measurements(record):
    result = values(record)
    for at, name in ((38, 'acceleration'), (86, 'pitch_response'), (88, 'yaw_response'),
                     (90, 'roll_response'), (118, 'gravity_term'), (120, 'speed_offset')):
        result[name] = integer(record, at, signed=True)
    # C2D70C/mark_record_pending changes the bank filter's coordinate sign.
    bank = integer(record, 84, signed=True)
    result['bank_response'] = -bank if integer(record, 80) else bank
    return result


def difference(value, reference, angle):
    delta = value - reference
    return (delta + 180) % 360 - 180 if angle else delta


def summarize(path, destination, authority=None):
    header, cases, live, finish = read_probe(path)
    identity = None
    if authority:
        reference = load(authority)
        # The complete-update probe observes every pre-input call. The demo
        # authority emits only changed cursor/stage boundaries. Require every
        # authority boundary at its exact tick and cursor; never fit an offset.
        actual = {}
        for row in live:
            key = row['tick'], row['cursor']
            if key in actual and actual[key] != row['records']:
                raise ValueError('Ambiguous live actor records at the same tick and cursor')
            actual[key] = row['records']
        for row in reference['rows']:
            if actual.get((row['tick'], row['cursor'])) != row['records']:
                raise ValueError(f"Live trajectory differs at reference tick {row['tick']}, cursor {row['cursor']}")
        identity = {'matched_boundaries': len(reference['rows']), 'observed_pre_input_calls': len(live),
                    'authority_sha256': hashlib.sha256(authority.read_bytes()).hexdigest()}
    destination.mkdir(parents=True, exist_ok=True)
    differences, transitions = defaultdict(list), []
    with (destination / 'local-errors.csv').open('w', newline='', encoding='utf-8') as stream:
        writer = csv.writer(stream)
        writer.writerow(['sample', 'pal_tick', 'actor', 'stable', 'field', 'source', 'lower', 'upper',
                         'endpoint_error', 'minimum_bracket_error'])
        for row in cases:
            cores = row['cores']
            signatures = {key: mode(record) for key, record in cores.items()}
            stable = len(set(signatures.values())) == 1 and active(cores['source']) and row['sample'] > 0
            if len(set(signatures.values())) != 1:
                transitions.append({'sample': row['sample'], 'pal_tick': row['tick'], 'actor': ACTORS[row['slot']],
                                    'modes': {key: list(value) for key, value in signatures.items()}})
            samples = {key: measurements(record) for key, record in cores.items()}
            weight = (row['denominator'] - (row['steps'] - 1) * row['numerator']) / row['numerator']
            for field, source in samples['source'].items():
                lower, upper = samples['lower'][field], samples['upper'][field]
                angle = field.endswith('_deg')
                low_error = difference(lower, source, angle)
                # Unwrap the upper state against the lower state before measuring.
                high_error = low_error + difference(upper, lower, angle)
                error = low_error + weight * (high_error - low_error)
                bracket = 0 if min(low_error, high_error) <= 0 <= max(low_error, high_error) else min(abs(low_error), abs(high_error))
                writer.writerow([row['sample'], row['tick'], ACTORS[row['slot']], int(stable), field,
                                 source, lower, upper, error if stable else '', bracket if stable else ''])
                if stable:
                    differences[row['slot'], field].append((row['sample'], error, bracket))
    actors = {name: {} for name in ACTORS.values()}
    for (slot, field), rows in differences.items():
        worst = max(rows, key=lambda row: abs(row[1]))
        actors[ACTORS[slot]][field] = {'cases': len(rows),
            'mean_error': sum(row[1] for row in rows) / len(rows),
            'rms_error': math.sqrt(sum(row[1] ** 2 for row in rows) / len(rows)),
            'maximum_absolute_error': abs(worst[1]), 'worst_sample': worst[0],
            'maximum_minimum_bracket_error': max(row[2] for row in rows)}
    result = {'format': 'FA18_LOCAL_UPDATE_ERROR_V1', 'rate': header['rate'],
        'probe_sha256': hashlib.sha256(path.read_bytes()).hexdigest(),
        'source_replay': finish, 'live_identity': identity,
        'endpoint': 'known timestep fraction between adjacent fine states; no fitted time offset',
        'scope': 'identical entry, fresh fine accumulators per case; not cumulative gameplay qualification',
        'actors': actors, 'mode_transitions': transitions}
    (destination / 'local-errors.json').write_text(json.dumps(result, indent=2) + '\n', encoding='utf-8')
    return result


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('probe', type=Path)
    parser.add_argument('--output', required=True, type=Path)
    parser.add_argument('--authority', type=Path, help='Complete calibrated legacy demo trace, to verify observer isolation')
    args = parser.parse_args()
    try:
        result = summarize(args.probe, args.output, args.authority)
    except (ValueError, KeyError, OSError) as error:
        parser.exit(1, f'Flight update comparison failed: {error}\n')
    print(f"Original updates reproduced: {result['source_replay']['cases']}; mode transitions: {len(result['mode_transitions'])}")
    for actor, metrics in result['actors'].items():
        print(actor, ', '.join(f"{field} RMS={metrics[field]['rms_error']:.6g}" for field in ('altitude_ft', 'pitch_deg', 'yaw_deg', 'roll_deg') if field in metrics))
    return 0


if __name__ == '__main__':
    raise SystemExit(main())
