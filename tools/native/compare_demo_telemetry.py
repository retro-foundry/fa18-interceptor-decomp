"""Export player/enemy/missile telemetry and compare recorded input intervals.

Source fields: C3201A position units (1024 = five feet), C31F4C speed / 12,
C149BE/C14B16 motion increments, C2D408 Euler words (28800 = one turn).
No time-offset fitting, parameter fitting, simulation writes or interpolation.
"""
import argparse
import csv
import json
import math
from pathlib import Path
from check_demo_gameplay import load, integer, active, damage, recorded_checkpoints

ACTORS = {0: 'player', 10: 'enemy', 1: 'missile'}
FIELDS = ('altitude_ft', 'pitch_deg', 'yaw_deg', 'roll_deg',
          'velocity_x_mps', 'velocity_y_mps', 'velocity_z_mps', 'speed_knots')


def values(record):
    angles = [(integer(record, at) % 28800) * 360 / 28800 for at in (102, 104, 106)]
    angles = [angle - 360 if angle >= 180 else angle for angle in angles]
    # An unscaled displacement represents 10287/74080 seconds. Algebraically
    # metres/unit divided by this duration is exactly 463/43200.
    return dict(zip(FIELDS, [integer(record, 24, 4, True) * 5 / 1024, *angles,
        *(integer(record, at, 4, True) * 463 / 43200 for at in (62, 66, 70)),
        integer(record, 110) / 12]))


def checkpoints(trace):
    if trace['header']['rate'] and any('source_due' not in row for row in trace['rows']):
        raise ValueError('Fine trace needs source_due; rebuild the demo observer')
    return recorded_checkpoints(trace)


def compare(reference, current, output, plots=True):
    output.mkdir(parents=True, exist_ok=True)
    tracks = {'legacy': reference, 'current': current}
    with (output / 'telemetry.csv').open('w', newline='', encoding='utf-8') as destination:
        writer = csv.DictWriter(destination, fieldnames=['build', 'seconds', 'pal_tick',
            'input_sample', 'source_due', 'actor', 'slot', 'active', 'state',
            'flags', 'header', 'position_x', 'position_y', 'position_z', *FIELDS])
        writer.writeheader()
        for label, trace in tracks.items():
            for row in trace['rows']:
                for slot, name in ACTORS.items():
                    record = row['core'][slot]
                    writer.writerow(dict(build=label, seconds=row['us'] / 1e6,
                        pal_tick=row['tick'], input_sample=row['sample'],
                        source_due=row.get('source_due', 1), actor=name, slot=slot,
                        active=int(active(record)), state=record[5], flags=integer(record, 0),
                        header=integer(record, 2), position_x=integer(record, 20, 4, True),
                        position_y=integer(record, 24, 4, True), position_z=integer(record, 28, 4, True),
                        **values(record)))
    a, b = checkpoints(reference), checkpoints(current)
    common = sorted(a.keys() & b.keys())
    first_damage = next((row['sample'] for row in current['rows']
                         if damage(row['core'][0])), None)
    report = {'comparison': 'last fine pre-input state before next recorded command; no fitted time offset',
              'phase_uncertainty_seconds': 1 / current['header']['rate'] if current['header']['rate'] else 0,
              'first_player_damage_sample': first_damage,
              'legacy_samples': len(a), 'current_samples': len(b), 'actors': {}}
    with (output / 'paired-telemetry.csv').open('w', newline='', encoding='utf-8') as destination:
        writer = csv.writer(destination)
        writer.writerow(['sample', 'actor', 'field', 'legacy', 'current', 'difference'])
        for slot, name in ACTORS.items():
            metrics = {}
            for field in FIELDS:
                differences = []
                for sample in common:
                    old, new = a[sample]['core'][slot], b[sample]['core'][slot]
                    if not active(old) or not active(new):
                        continue
                    original, changed = values(old)[field], values(new)[field]
                    delta = changed - original
                    if field.endswith('_deg'):
                        delta = (delta + 180) % 360 - 180
                    differences.append((sample, delta))
                    writer.writerow([sample, name, field, original, changed, delta])
                worst = max(differences, key=lambda item: abs(item[1]), default=None)
                undamaged = [(sample, delta) for sample, delta in differences
                             if first_damage is None or sample < first_damage]
                before = max(undamaged, key=lambda item: abs(item[1]), default=None)
                metrics[field] = {'paired_samples': len(differences),
                                  'maximum_absolute_difference': abs(worst[1]) if worst else None,
                                  'worst_sample': worst[0] if worst else None,
                                  'rms_difference': math.sqrt(sum(d*d for _, d in differences) / len(differences)) if differences else None,
                                  'before_player_damage': {'paired_samples': len(undamaged),
                                      'maximum_absolute_difference': abs(before[1]) if before else None,
                                      'worst_sample': before[0] if before else None}}
            report['actors'][name] = metrics
    (output / 'telemetry-comparison.json').write_text(json.dumps(report, indent=2) + '\n')
    if plots:
        import matplotlib
        matplotlib.use('Agg')
        import matplotlib.pyplot as plt
        for slot, name in ACTORS.items():
            figure, axes = plt.subplots(len(FIELDS), 1, figsize=(12, 17), sharex=True,
                                        constrained_layout=True)
            for label, rows in (('Pre-change ~7.2 Hz', a), ('Current', b)):
                samples = sorted(rows)
                series = [values(rows[sample]['core'][slot]) for sample in samples]
                for axis, field in zip(axes, FIELDS):
                    data = [value[field] if active(rows[sample]['core'][slot]) else math.nan
                            for sample, value in zip(samples, series)]
                    axis.plot(samples, data, label=label, linewidth=1)
                    axis.set_ylabel(field.replace('_', ' ')); axis.grid(alpha=0.3)
            axes[0].legend(); axes[-1].set_xlabel('Recorded input sample (last pre-input fine state)')
            figure.suptitle(f'Demo {name}: original source fields, same recorded input')
            figure.savefig(output / f'{name}-telemetry.png', dpi=150)
            plt.close(figure)
    return report


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('--legacy', type=Path, required=True)
    parser.add_argument('--current', type=Path, required=True)
    parser.add_argument('--output', type=Path, required=True)
    parser.add_argument('--no-plots', action='store_true')
    args = parser.parse_args()
    report = compare(load(args.legacy), load(args.current), args.output, not args.no_plots)
    print(json.dumps(report, indent=2))


if __name__ == '__main__':
    main()
