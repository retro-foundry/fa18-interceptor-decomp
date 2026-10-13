"""Qualify the desktop timing oracle and read-only parallel observer.

Requires traces from the pinned pre-adapter desktop executable, its calibrated
legacy observer, an ordinary 60 Hz observer, and the parallel observer with
corrections disabled. Original CPU execution parity is outside this check.
Exit 1 whenever strict whole-demo gameplay comparison fails.
"""
import argparse
import hashlib
import json
from pathlib import Path
from check_demo_gameplay import load, lines, compare
from compare_demo_telemetry import compare as telemetry


def identity(expected, actual, expected_tick='tick', actual_tick='tick'):
    index = {row['iteration']: row for row in expected}
    differences = []
    matched = 0
    for row in actual:
        if 'iteration' not in row or row['iteration'] not in index:
            continue
        old = index[row['iteration']]
        matched += 1
        if (row['records'] != old['records'] or
                row[actual_tick] != old[expected_tick]):
            differences.append(row['iteration'])
    return {'expected_boundaries': len(index), 'matched_boundaries': matched,
            'different_boundaries': differences,
            'passed': matched == len(index) and not differences}


def digest(path):
    h = hashlib.sha256()
    with path.open('rb') as source:
        for block in iter(lambda: source.read(1024 * 1024), b''):
            h.update(block)
    return h.hexdigest()


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    for name in ('legacy', 'pinned', 'current', 'shadow', 'reference', 'output'):
        parser.add_argument('--' + name, type=Path, required=True)
    parser.add_argument('--legacy-commit', required=True)
    parser.add_argument('--current-commit', required=True)
    parser.add_argument('--no-plots', action='store_true')
    args = parser.parse_args()
    legacy, current, shadow, reference = (load(getattr(args, name))
                                         for name in ('legacy', 'current', 'shadow', 'reference'))
    if legacy['header']['timing'] != 'legacy' or legacy['header']['rate'] != 0:
        raise ValueError('Need the calibrated pre-adapter cadence, not --timing original')
    pinned = list(lines(args.pinned))
    if (pinned[0].get('format') != 'FA18_FLIGHT_TRACE_V2' or
            pinned[0].get('boundary') != 'C0EFD4/pre-input'):
        raise ValueError('Need the pinned desktop executable pre-input trace')
    args.output.mkdir(parents=True, exist_ok=True)
    report = {'scope': 'desktop recorded demo; pinned native pre-adapter model, not original CPU execution',
              'legacy_commit': args.legacy_commit, 'current_commit': args.current_commit,
              'artifacts': {name: {'path': str(getattr(args, name)),
                                   'sha256': digest(getattr(args, name))}
                            for name in ('legacy', 'pinned', 'current', 'shadow', 'reference')},
              'oracle_identity': identity(legacy['rows'], pinned, actual_tick='frame'),
              'parallel_reference_identity': identity(reference['rows'], legacy['rows']),
              'fast_model_identity_with_parallel_reference': identity(current['rows'], shadow['rows']),
              'gameplay': compare(legacy, current)}
    if len(current['rows']) != len(shadow['rows']):
        report['fast_model_identity_with_parallel_reference']['passed'] = False
    report['telemetry'] = telemetry(legacy, current, args.output, not args.no_plots)
    report['passed'] = (all(report[key]['passed'] for key in ('oracle_identity',
                         'parallel_reference_identity', 'fast_model_identity_with_parallel_reference'))
                        and report['gameplay']['passed'])
    (args.output / 'qualification.json').write_text(json.dumps(report, indent=2) + '\n')
    print(json.dumps({'passed': report['passed'],
                     'oracle_identity': report['oracle_identity'],
                     'parallel_reference_identity': report['parallel_reference_identity'],
                     'fast_model_identity_with_parallel_reference': report['fast_model_identity_with_parallel_reference'],
                     'gameplay_failures': report['gameplay']['failures']}, indent=2))
    return 0 if report['passed'] else 1


if __name__ == '__main__':
    raise SystemExit(main())
