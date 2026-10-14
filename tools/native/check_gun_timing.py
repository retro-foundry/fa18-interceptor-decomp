"""Qualify actual gun entries against the unadapted C1518C owner, offline.

No demo guidance, live second model or gameplay state seeding. Fine movement
is compared at its known bracket of one original time interval. Ordinary
keyboard controls supply real rounds; complete missions check live damage.
"""
import argparse
import hashlib
import json
import math
import os
from pathlib import Path
import subprocess
import tempfile

from check_demo_gameplay import ROOT, compress, integer, lines
from tour_pilot_fixture import load_tour_pilot


def analyze(path):
    position, velocity, lifetimes, bursts, finish = [], [], [], [], None
    initial, startup, expiry = 0, 0, 0
    for row in lines(path):
        if row.get('finished'):
            finish = row
        elif row.get('burst'):
            if row['ammo'][0] != row['ammo'][1]:
                bursts.append(row)
            assert row['ammo'][1:] == [row['ammo'][1]] * 3, 'Fine ammunition cadence differs'
            assert row['shots'][1:] == [row['shots'][1]] * 3, 'Fine gun-shot counter differs'
        elif 'before' in row:
            cores = {k: bytes.fromhex(row[k]) for k in ('before', 'source', 'lower', 'upper')}
            before, source = cores['before'], cores['source']
            if integer(before, 38) != 0x401:
                continue
            initial += 1
            if integer(source, 38) != 0x401:
                expiry += 1
                assert not any(integer(cores[k], 38) & 1 for k in ('lower', 'upper')), 'Round expiry differs'
                continue
            lifetimes.append(max(abs(integer(cores[k], 40, signed=True) - integer(source, 40, signed=True))
                                 for k in ('lower', 'upper')))
            if not integer(before, 36):
                startup += 1
                continue  # Source's one-update launch hold is a discrete transition.
            assert all(integer(cores[k], 38) == 0x401 for k in ('lower', 'upper')), 'Free round became inactive/impacted'
            alpha = row['denominator'] / row['numerator'] - (row['steps'] - 1)
            assert 0 < alpha <= 1

            def value(key, at, cell=False):
                core = cores[key]
                result = integer(core, at, 4, True)
                if cell and at in (0, 8):
                    result += integer(core, 48 if at == 0 else 50) * 0x400000
                return result

            for offsets, out, cell in (((0, 4, 8), position, True), ((12, 16, 20), velocity, False)):
                out.append(math.sqrt(sum((value('lower', at, cell) +
                    (value('upper', at, cell) - value('lower', at, cell)) * alpha - value('source', at, cell)) ** 2
                    for at in offsets)))
    assert finish and finish['cases'] > 3000 and not finish['source_replay_errors'] and not finish['violations']
    assert len(position) > 1000 and len(bursts) >= 50 and expiry >= 50

    def stats(values):
        return dict(cases=len(values), rms=math.sqrt(sum(x*x for x in values) / len(values)), maximum=max(values))

    return dict(source_replay=finish, free_position_units=stats(position), free_velocity_units=stats(velocity),
                lifetime_error_quanta=max(lifetimes), firing_intervals=len(bursts),
                round_entries=initial, startup_transitions=startup, expiry_transitions=expiry)


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('--probe', type=Path, required=True)
    args = parser.parse_args()
    work = Path(tempfile.mkdtemp(prefix='gun-timing-', dir=ROOT / 'build'))
    env = {k: v for k, v in os.environ.items() if not k.startswith(('FA18_', 'SDL_'))}
    env.update(SDL_AUDIODRIVER='dummy', SDL_VIDEODRIVER='dummy')
    report = dict(desktop_only=True, live_second_simulation=False, demo_guidance=False,
                  probe_sha256=hashlib.sha256(args.probe.read_bytes()).hexdigest(), rates={})
    for rate in ('50', '60', 'x7'):
        save = work / ('pilot-' + rate);save.mkdir();(save / 'config').write_bytes(load_tour_pilot(8))
        path = work / (rate + '.jsonl')
        run = subprocess.run([str(args.probe.resolve()), str(ROOT / 'local/media/fa18.adf'), str(save), rate, str(path)],
                             cwd=ROOT, env=env, capture_output=True, text=True, timeout=90)
        (work / (rate + '.log')).write_text(run.stdout + run.stderr)
        if path.exists():
            compress(path)
        assert run.returncode == 0, f'Gun source replay failed: {work}'
        metrics = analyze(path.with_suffix('.jsonl.gz'))
        # Quantization/bracket curvature only: <2 position units (~3 mm)
        # and one velocity unit, with exact lifetime and firing accounting.
        assert metrics['free_position_units']['maximum'] < 2
        assert metrics['free_velocity_units']['maximum'] < 1
        assert metrics['lifetime_error_quanta'] == 0
        report['rates'][rate] = metrics
        print(f'{rate}: gun movement, gravity, lifetime and ammunition cadence passed', flush=True)
    report['passed'] = True
    (work / 'qualification.json').write_text(json.dumps(report, indent=2) + '\n')
    print(f'Gun timing qualification retained in {work}')
    return 0


if __name__ == '__main__':
    raise SystemExit(main())
