"""Replay six sealed 50/60 Hz mission flights in the desktop executable.

Only earned availability and ordinary keyboard inputs enter the game. Full
final RAM, the earned save, menu return and cold Next Mission must reproduce
the qualified run. Runtime defaults include normal presentation interpolation.
"""
import argparse
import gzip
import hashlib
import json
import os
from pathlib import Path
import subprocess

from region_pilot_fixture import load_region_pilot
from tour_pilot_fixture import load_tour_pilot

ROOT = Path(__file__).resolve().parents[2]
FIXTURES = ROOT / 'tools/native/fixtures/desktop-missions-60-missile-damping'


def sha(data):
    return hashlib.sha256(data).hexdigest()


def seal(path, fixtures):
    report = json.loads(path.read_text())
    rates = {case['rate'] for case in report['cases']}
    assert len(rates)==1 and rates <= {'50','60'}
    rate = int(next(iter(rates)))
    cases = report['cases']
    gun_only = report.get('gun_only', False)
    if gun_only:
        assert len(cases) == 1 and cases[0]['mode'] == 4 and cases[0]['gun_combat']['passed']
        assert cases[0]['gun_combat']['hit_increments'][0] >= 3 and cases[0]['gun_combat']['hit_increments'][1:] == [0, 0]
    else:
        assert len(cases) == 6 and {case['mode'] for case in cases} == set(range(3, 9))
    assert all(case['passed'] and case['actual']['ram_equal'] for case in cases)
    work = path.resolve().parent
    manifest = dict(schema=1, simulation_hz=rate, demo_guidance=False, flight_state_seeded=False,
                    adf_sha256=report['adf_sha256'], runner_sha256=report['runner_sha256'], cases=[])
    if gun_only:
        manifest.update(gun_only=True, gun_combat=cases[0]['gun_combat'])
    fixtures.mkdir(exist_ok=True)

    def write_once(target, data):
        if target.exists():
            if target.read_bytes() != data:
                raise ValueError(f'Sealed fixture differs: {target}')
        else:
            target.write_bytes(data)

    for case in cases:
        directory = work / case['directory']
        mode = case['mode']
        initial = (work / 'qualified-pilot/config').read_bytes() if mode == 3 else load_region_pilot() if mode == 4 else load_tour_pilot(mode)
        assert sha(initial) == case['initial_config_sha256']
        keys = (directory / 'flight.e9k').read_bytes()
        assert sha(keys) == case['input_sha256']
        name = f'mission-{mode}.e9k.gz'
        write_once(fixtures / name, gzip.compress(keys, mtime=0))
        finish = next(row for row in case['endings'] if row.get('finished'))
        manifest['cases'].append(dict(mode=mode, weapon_strategy=case.get('weapon_strategy','normal'), initial_config_hex=initial.hex(), initial_config_sha256=sha(initial),
            input=name, input_sha256=sha(keys), frames=finish['tick'], physics_steps=finish['physics_steps'], simulation_us=finish['us'],
            saved_config_hex=(directory / 'pilot/config').read_bytes().hex(), saved_config_sha256=case['saved_config_sha256'],
            final_ram_sha256=case['final_ram_sha256'], next_mode=mode + 1 if mode < 8 else 3))
    write_once(fixtures / 'qualification.json', (json.dumps(manifest, indent=2) + '\n').encode())


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('--runner', type=Path, default=ROOT / 'build/native/fa18_native.exe')
    parser.add_argument('--out', type=Path, default=ROOT / 'build/desktop-full-mission-regression')
    parser.add_argument('--seal-from', type=Path, help='Create immutable fixtures from a fully verified 50/60 Hz diagnostic report')
    parser.add_argument('--fixtures', type=Path, default=FIXTURES, help='Versioned sealed qualification; historical inputs remain unchanged')
    args = parser.parse_args()
    if args.seal_from:
        seal(args.seal_from, args.fixtures)
        print('Sealed qualified desktop mission inputs')
        return 0
    manifest = json.loads((args.fixtures / 'qualification.json').read_text())
    rate = manifest['simulation_hz']
    assert rate in (50,60)
    adf = ROOT / 'local/media/fa18.adf'
    assert sha(adf.read_bytes()) == manifest['adf_sha256']
    out = args.out.resolve()
    base_out = out
    attempt = 1
    while (out / 'mission-3').exists():
        attempt += 1
        out = base_out.with_name(base_out.name + f'-attempt-{attempt}')
    out.mkdir(parents=True, exist_ok=True)
    env = {k: v for k, v in os.environ.items() if not k.startswith(('FA18_', 'SDL_'))}
    env.update(SDL_AUDIODRIVER='dummy', SDL_VIDEODRIVER='dummy')
    report = dict(schema=1, simulation_hz=rate, desktop_only=True, demo_guidance=False, flight_state_seeded=False,
                  runner_sha256=sha(args.runner.read_bytes()), reference_runner_sha256=manifest['runner_sha256'], cases=[])
    next_input = out / 'next.e9k'
    next_input.write_text('E9K_INPUT_V1\nF 1800 K 32 0 0 1\nF 1802 K 32 0 0 0\nF 3000 K 55 0 0 1\nF 3002 K 55 0 0 0\n')
    for reference in manifest['cases']:
        mode = reference['mode']
        directory = out / f'mission-{mode}'
        if directory.exists():
            raise ValueError(f'Use a fresh output directory; existing results are retained: {directory}')
        directory.mkdir()
        save = directory / 'pilot'
        save.mkdir()
        initial = bytes.fromhex(reference['initial_config_hex'])
        assert sha(initial) == reference['initial_config_sha256']
        (save / 'config').write_bytes(initial)
        controls = gzip.decompress((args.fixtures / reference['input']).read_bytes())
        assert sha(controls) == reference['input_sha256']
        replay = directory / 'flight.e9k'
        replay.write_bytes(controls)
        data = directory / 'final.dat'
        memory = directory / 'memory.json'
        base = [str(args.runner.resolve()), '--headless', '--timing', 'fixed', '--simulation-hz', str(rate),
                '--demo-corrections', 'off', '--adf', str(adf), '--save-dir', str(save)]
        run = subprocess.run([*base, '--replay', str(replay), '--frames', str(reference['frames']),
                              '--data-out', str(data), '--memory-report', str(memory)],
                             cwd=ROOT, env=env, capture_output=True, text=True, timeout=240)
        (directory / 'run.log').write_text(run.stdout + run.stderr)
        state = next((json.loads(line) for line in run.stdout.splitlines() if line.startswith('{')), None)
        allocation = json.loads(memory.read_text()) if memory.exists() else None
        ram_equal = data.exists() and sha(data.read_bytes()) == reference['final_ram_sha256']
        saved_equal = (save / 'config').read_bytes().hex() == reference['saved_config_hex']
        passed = bool(run.returncode == 0 and ram_equal and saved_equal and state and allocation and
            state['screen'] == 'menu' and state['stage'] == 'C0FCB4' and state['mode'] == 0 and
            state['simulation_steps'] == reference['physics_steps'] and state['simulation_us'] == reference['simulation_us'] and
            state['interpolation_enabled'] and not any(state[key] for key in
                ('postflight_resets', 'input_queued', 'host_replay_pending', 'cpu_emulation', 'chipset_emulation')) and
            not any(allocation[key] for key in ('project_gameplay_heap_violations', 'sdl_failures', 'sdl_gameplay_pool_requests')))
        if data.exists():
            data.with_suffix('.dat.gz').write_bytes(gzip.compress(data.read_bytes(), mtime=0))
            data.unlink()
        next_state = None
        if passed:
            cold = subprocess.run([*base, '--replay', str(next_input), '--frames', '3004'], cwd=ROOT, env=env,
                                  capture_output=True, text=True, timeout=30)
            (directory / 'next.log').write_text(cold.stdout + cold.stderr)
            next_state = next((json.loads(line) for line in cold.stdout.splitlines() if line.startswith('{')), None)
            passed = bool(cold.returncode == 0 and next_state and next_state['mode'] == reference['next_mode'] and
                          next_state['screen'] == 'mode-intro' and next_state['stage'] == 'C0FECE' and
                          (save / 'config').read_bytes().hex() == reference['saved_config_hex'] and
                          not any(next_state[key] for key in ('input_queued', 'host_replay_pending', 'postflight_resets')))
        report['cases'].append(dict(mode=mode, passed=passed, final_ram_equal=ram_equal, saved_equal=saved_equal,
                                    canonical=state, memory=allocation, next_mission=next_state))
        report['all_completed'] = all(case['passed'] for case in report['cases'])
        (out / 'qualification.json').write_text(json.dumps(report, indent=2) + '\n')
        print(f'Mission {mode}: {"passed" if passed else "FAILED"}', flush=True)
    return 0 if report['all_completed'] else 1


if __name__ == '__main__':
    raise SystemExit(main())
