"""Check the whole desktop disk demo against the pre-adapter calibrated path.

Compare at recorded byte positions and at C0EFD4/pre-input, never by fitting
wall-clock offsets. Exit 1 for gameplay differences; retain compressed traces
and qualification.json. This checks timing-change regressions, not original
CPU execution parity or gameplay outside the recorded demo.
"""
import argparse
import gzip
import hashlib
import json
import math
import os
from pathlib import Path
import subprocess
import tempfile

ROOT = Path(__file__).resolve().parents[2]
FEET_PER_POSITION_UNIT = 5 / 1024  # Original C3201A readout.
BUDGET = 512 * 1024 * 1024


def integer(record, offset, size=2, signed=False):
    return int.from_bytes(record[offset:offset + size], 'big', signed=signed)


def active(record):
    return bool(integer(record, 0) & 0x40)


def damage(record):
    return bool(integer(record, 0) & 0x200 or record[32] & 2)


def ground(record):
    # Indexed flight update's header(record)&0x0080 and C25B66's BYTE +3 bit 7.
    return bool(record[3] & 0x80)


def lines(path):
    opener = gzip.open if path.suffix == '.gz' else open
    with opener(path, 'rt', encoding='utf-8') as source:
        for line in source:
            yield json.loads(line)


def load(path):
    iterator = iter(lines(path))
    header = next(iterator)
    if header.get('format') != 'FA18_DESKTOP_DEMO_V2':
        raise ValueError(f'Wrong trace format: {path}')
    if header.get('boundary') != 'C0EFD4/pre-input':
        raise ValueError('Wrong gameplay comparison boundary')
    rows, ending, finish = [], None, None
    last_iteration = 0
    for row in iterator:
        if row.get('finished'):
            finish = row
        elif 'demo_end_us' in row:
            ending = row
        elif 'records' in row:
            if row['iteration'] <= last_iteration:
                raise ValueError('Non-monotonic pre-input boundaries')
            last_iteration = row['iteration']
            row['core'] = [bytes.fromhex(record) for record in row['records']]
            if len(row['core']) != 16 or any(len(record) != 164 for record in row['core']):
                raise ValueError('Incomplete actor record cores')
            row['sample'] = row['cursor'] - header['recording_start']
            if ending is None:
                rows.append(row)
    if not rows or finish is None or finish.get('failed'):
        raise ValueError('Incomplete bounded demo capture')
    return {'header': header, 'rows': rows, 'ending': ending, 'finish': finish}


def recorded_checkpoints(trace):
    """Observe the last fine state before the next recorded command.

    The source's pre-input state is the held interval endpoint; the first
    high-rate state after consuming a command is near its start. Keep event
    detection at every fine step, and numeric comparisons at this boundary.
    """
    result = {}
    for row in trace['rows']:
        if row['sample'] <= 0:
            continue
        if trace['header']['rate'] and 'source_due' in row:
            if row['source_due']:
                result[row['sample']] = row
        else:
            result.setdefault(row['sample'], row)
    return result


def summarize(trace):
    events, lifecycle = {}, []
    checkpoints = recorded_checkpoints(trace)
    previous = None
    ai_states, camera = [], []
    invalid_angles = []

    def event(name, row):
        events.setdefault(name, []).append({'sample': row['sample'], 'seconds': row['us'] / 1e6})

    for row in trace['rows']:
        player, missile, enemy = (row['core'][slot] for slot in (0, 1, 10))
        state = enemy[5]
        if active(enemy) and (not ai_states or ai_states[-1]['state'] != state):
            ai_states.append({'sample': row['sample'], 'state': state})
        view = [row['view'], row['side']]
        if not camera or camera[-1]['view'] != view:
            camera.append({'sample': row['sample'], 'view': view})
        for slot, record in enumerate(row['core']):
            if active(record) and any(integer(record, at) >= 28800 for at in (102, 104, 106)):
                invalid_angles.append({'sample': row['sample'], 'slot': slot})
        if previous:
            old = previous['core']
            for slot, record in enumerate(row['core']):
                if active(old[slot]) != active(record):
                    lifecycle.append({'sample': row['sample'], 'slot': slot,
                                      'active': active(record), 'kind': record[98]})
            if ground(old[0]) and not ground(player):
                event('takeoff', row)
            if not ground(old[0]) and ground(player):
                event('touchdown', row)
            if not active(old[1]) and active(missile):
                event('missile_launch', row)
            if active(old[1]) and not active(missile):
                event('missile_removed', row)
            # change_bit(record+2,4) is a BYTE operation: word mask 0x1000.
            if not integer(old[10], 2) & 0x1000 and integer(enemy, 2) & 0x1000:
                event('enemy_hit', row)
            if active(old[10]) and not active(enemy):
                event('enemy_removed', row)
            if not damage(old[0]) and damage(player):
                event('player_damage', row)
            if active(old[0]) and not active(player):
                event('player_removed', row)
            if (events.get('touchdown') and active(player) and ground(player)
                    and integer(player, 110) == 0 and integer(old[0], 110) != 0):
                event('landing_stop', row)
        previous = row
    if trace['ending']:
        end = trace['ending']
        events['recording_end'] = [{'sample': end['cursor_before'] - trace['header']['recording_start'],
                                   'seconds': end['demo_end_us'] / 1e6}]
    return {'events': events, 'ai_states': ai_states, 'camera': camera,
            'lifecycle': lifecycle, 'invalid_angles': invalid_angles,
            'sample_count': len(checkpoints), 'last_sample': max(checkpoints, default=0),
            'finish': trace['finish']}, checkpoints


def compare(reference, current):
    a, ap = summarize(reference)
    b, bp = summarize(current)
    failures = []
    required = ('takeoff', 'missile_launch', 'enemy_hit', 'enemy_removed',
                'touchdown', 'landing_stop', 'recording_end')
    for name in required:
        if not a['events'].get(name):
            failures.append(f'Oracle did not exercise {name}; qualification incomplete')
    for name in sorted(set(a['events']) | set(b['events'])):
        expected = [event['sample'] for event in a['events'].get(name, [])]
        actual = [event['sample'] for event in b['events'].get(name, [])]
        if expected != actual:
            failures.append(f'{name}: original samples {expected}, current samples {actual}')
    for key in ('ai_states', 'camera', 'lifecycle'):
        if a[key] != b[key]:
            failures.append(f'{key} transitions differ at recorded input positions')
    if b['invalid_angles']:
        failures.append('Current trace contains active records with invalid orientation words')
    for name, result in (('original', a), ('current', b)):
        if result['finish']['violations']:
            failures.append(f'{name}: gameplay allocation violations')
    if a['last_sample'] != b['last_sample']:
        failures.append(f"Recording coverage: original {a['last_sample']}, current {b['last_sample']}")
    if a['finish']['player_active'] != b['finish']['player_active']:
        failures.append('Player survival differs')
    if reference['ending'] and current['ending']:
        for key in ('player_active', 'screen', 'mode', 'stage'):
            if a['finish'][key] != b['finish'][key]:
                failures.append(f'Post-recording {key} differs')

    controls = []
    trajectory = {}
    common = sorted(set(ap) & set(bp))
    for sample in common:
        old, new = ap[sample]['core'][0], bp[sample]['core'][0]
        # Original recorder stick history + throttle phase/hold low nibble.
        original_control = list(old[40:44]) + [old[57] & 15]
        current_control = list(new[40:44]) + [new[57] & 15]
        if original_control != current_control:
            controls.append({'sample': sample, 'original': original_control, 'current': current_control})
    if controls:
        failures.append(f'Recorded control history differs at {len(controls)} common input samples')
    for slot in (0, 1, 10):
        maximum, first_difference = None, None
        for sample in common:
            old, new = ap[sample]['core'][slot], bp[sample]['core'][slot]
            if not active(old) or not active(new):
                continue
            old_position = [integer(old, at, 4, True) for at in (20, 24, 28)]
            new_position = [integer(new, at, 4, True) for at in (20, 24, 28)]
            distance = math.dist(old_position, new_position) * FEET_PER_POSITION_UNIT
            if maximum is None or distance > maximum['separation_feet']:
                maximum = {'sample': sample, 'separation_feet': distance,
                           'original_xyz': old_position, 'current_xyz': new_position}
            if first_difference is None and old[20:32] != new[20:32]:
                first_difference = sample
        trajectory[str(slot)] = {'first_position_difference_sample': first_difference,
                                 'maximum_separation': maximum}
    record_fields = {}
    # Direct source fields; numeric differences locate divergence, while the
    # transitions above assert expiry/damage/outcome semantics. Fractional
    # substeps need not be byte-identical to a single coarse source increment.
    for slot in (0, 1, 10):
        fields = {}
        for name, at, size, signed in (('expiry_timer', 76, 2, True),
                                      ('fuel', 114, 4, False),
                                      ('speed_readout', 110, 2, True),
                                      ('hit_counter', 60, 1, False),
                                      ('bank_filter', 84, 2, True)):
            differences = []
            for sample in common:
                old, new = ap[sample]['core'][slot], bp[sample]['core'][slot]
                if not active(old) or not active(new):
                    continue
                before, after = integer(old, at, size, signed), integer(new, at, size, signed)
                if before != after:
                    differences.append({'sample': sample, 'original': before, 'current': after})
            fields[name] = {'differing_samples': len(differences),
                            'first_difference': differences[0] if differences else None,
                            'maximum_absolute_difference': max((abs(d['current'] - d['original'])
                                                               for d in differences), default=0)}
        record_fields[str(slot)] = fields
    return {'passed': not failures, 'failures': failures, 'original': a, 'current': b,
            'control_history': {'common_samples': len(common), 'differences': len(controls),
                                'first_differences': controls[:8]},
            'trajectory': trajectory, 'record_fields': record_fields}


def compress(path):
    target = path.with_suffix(path.suffix + '.gz')
    with path.open('rb') as source, target.open('wb') as destination:
        with gzip.GzipFile(filename='', mode='wb', fileobj=destination, mtime=0) as output:
            for block in iter(lambda: source.read(1024 * 1024), b''):
                output.write(block)
    path.unlink()
    return target


def run(command, log):
    result = subprocess.run(command, cwd=ROOT,
                            env=dict(os.environ, SDL_AUDIODRIVER='dummy', SDL_VIDEODRIVER='dummy'),
                            capture_output=True, text=True, timeout=90)
    log.write_text(result.stdout + result.stderr, encoding='utf-8')
    if result.returncode:
        raise RuntimeError(f'Runner exited {result.returncode}; see {log.name}')
    return result


def verify_desktop(exe, adf, work, name, trace, timing=None, extra_arguments=()):
    """Validate sparse observer cores against the real, fully rendered executable."""
    path = work / f'desktop-{name}.jsonl'
    saves = Path(tempfile.mkdtemp(prefix=f'desktop-{name}-saves-', dir=work))
    (saves / 'graphics').write_text('0')
    frames = trace['finish']['us'] // 20000
    result = run([str(exe), '--adf', str(adf), '--save-dir', str(saves), '--demo', '--headless',
         '--timing', timing or trace['header']['timing'], '--aspect', 'original', '--frames', str(frames),
         '--flight-trace', str(path), *extra_arguments], work / f'desktop-{name}.log')
    expected = {row['iteration']: row for row in trace['rows']}
    matched, differences = 0, []
    for row in lines(path):
        source = expected.get(row.get('iteration'))
        if source:
            matched += 1
            if row['records'] != source['records'] or row['frame'] != source['tick']:
                differences.append(row['iteration'])
    size = path.stat().st_size
    compress(path)
    stats = json.loads(result.stdout)
    return {'samples': len(expected), 'matched': matched, 'differences': differences[:8],
            'trace_bytes': size, 'executable_sha256': hashlib.sha256(exe.read_bytes()).hexdigest(),
            'simulation_hz': stats.get('simulation_hz'),
            'interpolation_enabled': stats.get('interpolation_enabled', False),
            'passed': matched == len(expected) and not differences}


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('--runner', type=Path, required=True, help='fa18_native_demo_trace executable')
    parser.add_argument('--desktop', type=Path, help='Also verify against fa18_native executable')
    parser.add_argument('--legacy-desktop', type=Path,
                        help='Pinned pre-adapter desktop executable (b6dfcdc), for oracle identity')
    parser.add_argument('--adf', type=Path, default=ROOT / 'local/media/fa18.adf')
    parser.add_argument('--output', type=Path, default=ROOT / 'build/desktop-demo-original-oracle')
    args = parser.parse_args()
    work = args.output.resolve()
    work.mkdir(parents=True, exist_ok=True)
    traces, identity = {}, {}
    for name, rate in (('original', 'legacy'), ('current', 60)):
        path = work / f'{name}.jsonl'
        saves = Path(tempfile.mkdtemp(prefix=f'{name}-saves-', dir=work))
        (saves / 'graphics').write_text('0')
        print(f'Capturing complete desktop {name} demo...', flush=True)
        run([str(args.runner.resolve()), str(args.adf.resolve()), str(saves), str(rate), '600', str(path)],
            work / f'{name}.log')
        if path.stat().st_size > BUDGET:
            raise RuntimeError('Desktop trace exceeded the capture budget')
        traces[name] = load(path)
        identity[name] = {'trace_sha256': hashlib.sha256(path.read_bytes()).hexdigest(),
                          'runner_sha256': hashlib.sha256(args.runner.read_bytes()).hexdigest()}
        compress(path)
    if compare(traces['original'], traces['original'])['failures']:
        raise RuntimeError('Oracle self-comparison failed; acceptance check is not valid')
    report = compare(traces['original'], traces['current'])
    report.update(desktop_only=True, oracle='Native pre-adapter calibrated ~7.2 Hz demo; original CPU execution not claimed',
                  comparison='C0EFD4/pre-input, same recorded byte cursor; no wall-time fitting',
                  adf_sha256=hashlib.sha256(args.adf.read_bytes()).hexdigest(), identity=identity,
                  oracle_self_comparison_passed=True)
    if args.desktop or args.legacy_desktop:
        report['desktop_validation'] = {}
        for name, exe in (('original', args.legacy_desktop), ('current', args.desktop)):
            if exe is None:
                continue
            trace = traces[name]
            print(f'Verifying {name} trace against desktop executable...', flush=True)
            validation = verify_desktop(exe.resolve(), args.adf.resolve(), work, name, trace,
                                        'fixed' if name == 'original' else None,
                                        ('--demo-corrections', 'off') if name == 'current' else ())
            report['desktop_validation'][name] = validation
            if not validation['passed']:
                report['failures'].append(f'{name}: diagnostic observer differs from desktop executable')
        report['passed'] = not report['failures']
    (work / 'qualification.json').write_text(json.dumps(report, indent=2) + '\n', encoding='utf-8')
    print(json.dumps({key: report[key] for key in ('passed', 'failures', 'control_history', 'trajectory')}, indent=2))
    return int(not report['passed'])


if __name__ == '__main__':
    raise SystemExit(main())
