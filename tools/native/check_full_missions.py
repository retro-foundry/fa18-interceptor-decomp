"""Complete normal-key desktop missions at each selected simulation rate.

Earned pilot logs admit missions; no flight state or outcome is supplied. Keep
every failure, continue the remaining missions, and distinguish test-pilot
failures from demonstrated gameplay regressions. Demo assistance is absent.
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


def sha(path):
    return hashlib.sha256(path.read_bytes()).hexdigest()


def compress(path):
    with path.open('rb') as source, gzip.open(path.with_suffix(path.suffix + '.gz'), 'wb', compresslevel=9) as target:
        while block := source.read(65536):
            target.write(block)
    path.unlink()


def verify_playable(runner, adf, case, rate, config, finish, env):
    save = case / 'actual-pilot'
    save.mkdir()
    (save / 'config').write_bytes(config)
    data = case / 'actual-final.dat'
    memory = case / 'actual-memory.json'
    command = [str(runner.resolve()), '--headless', '--timing', 'fixed', '--simulation-hz', rate,
               '--demo-corrections', 'off', '--aspect', 'original', '--adf', str(adf), '--save-dir', str(save),
               '--replay', str(case / 'flight.e9k'), '--frames', str(finish['tick']),
               '--data-out', str(data), '--memory-report', str(memory)]
    run = subprocess.run(command, cwd=ROOT, env=env, capture_output=True, text=True, timeout=240)
    (case / 'actual.log').write_text(run.stdout + run.stderr)
    state = next((json.loads(line) for line in run.stdout.splitlines() if line.startswith('{')), None)
    allocation = json.loads(memory.read_text()) if memory.exists() else None
    saved_equal = (save / 'config').read_bytes() == (case / 'pilot/config').read_bytes()
    ram_equal = data.exists() and sha(data) == sha(case / 'flight.final.dat')
    passed = bool(run.returncode == 0 and state and allocation and saved_equal and ram_equal and
                  state['screen'] == 'menu' and state['stage'] == 'C0FCB4' and state['mode'] == 0 and
                  state['frames'] == finish['tick'] and state['simulation_steps'] == finish['physics_steps'] and
                  state['simulation_us'] == finish['us'] and state['interpolation_enabled'] and
                  not any(state[key] for key in ('postflight_resets', 'input_queued', 'host_replay_pending', 'cpu_emulation', 'chipset_emulation')) and
                  not any(allocation[key] for key in ('project_gameplay_heap_violations', 'sdl_failures', 'sdl_gameplay_pool_requests')))
    actual = dict(returncode=run.returncode, passed=passed, saved_equal=saved_equal, ram_equal=ram_equal,
                  canonical=state, memory=allocation, final_ram_sha256=sha(data) if data.exists() else None)
    if data.exists():
        compress(data)
    return actual


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('--test', type=Path, default=ROOT / 'build/native-cmake/native/Release/fa18_native_mission_flight_check_test.exe')
    parser.add_argument('--runner', type=Path, default=ROOT / 'build/native/fa18_native.exe')
    parser.add_argument('--out', type=Path, required=True)
    parser.add_argument('--rates', nargs='+', choices=('legacy', '50', '60', 'x7'), default=['legacy', '50', '60', 'x7'])
    parser.add_argument('--modes', nargs='+', type=int, choices=range(3, 9), default=list(range(3, 9)))
    parser.add_argument('--seconds', type=int, default=1200)
    parser.add_argument('--verify-playable', action='store_true', help='Replay successful fixed-rate flights in the actual desktop executable; require full final RAM and save equality')
    parser.add_argument('--gun-only', action='store_true', help='Select the cannon through ordinary keys in the diagnostic combat pilot')
    args = parser.parse_args()
    out = args.out.resolve()
    out.mkdir(parents=True, exist_ok=True)
    env = {k: v for k, v in os.environ.items() if not k.startswith(('FA18_', 'SDL_'))}
    env.update(SDL_AUDIODRIVER='dummy', SDL_VIDEODRIVER='dummy')
    adf = ROOT / 'local/media/fa18.adf'
    report = dict(schema=1, desktop_only=True, demo_guidance=False, flight_state_seeded=False,
                  test_sha256=sha(args.test), runner_sha256=sha(args.runner), adf_sha256=sha(adf), gun_only=args.gun_only, cases=[])
    # Obtain an actual qualified log through the existing sealed normal inputs.
    # This prepares availability only, and is not fine-rate qualification proof.
    qualified = out / 'qualified-pilot'
    if not qualified.exists():
        qualified.mkdir()
        base = [str(args.runner.resolve()), '--headless', '--adf', str(adf), '--save-dir', str(qualified), '--timing', 'original']
        fixtures = ROOT / 'tools/native/fixtures'
        ack = out / 'acknowledge.e9k'
        ack.write_text('E9K_INPUT_V1\nF 1800 K 32 0 0 1\nF 1802 K 32 0 0 0\n')
        commands = [('--frames', '9000', '--replay', str(fixtures / 'region-pilot-enlist.e9k')),
                    ('--frames', '45000', '--replay', str(ack), '--input', str(fixtures / 'carrier_qualification_game_input.fa18in'), '--iterations', '8038')]
        for index, extra in enumerate(commands):
            run = subprocess.run([*base, *extra], cwd=ROOT, env=env, capture_output=True, text=True, timeout=180)
            (out / f'prepare-{index}.log').write_text(run.stdout + run.stderr)
            if run.returncode:
                raise RuntimeError(f'Availability preparation failed: {run.stderr}')
    expected = json.loads((ROOT / 'tools/native/fixtures/region-flight-pilot.json').read_text())
    if sha(qualified / 'config') != expected['qualification_config_sha256']:
        raise RuntimeError('Availability preparation did not reproduce the sealed earned qualification')
    report['qualified_config_sha256'] = sha(qualified / 'config')
    configs = {3: (qualified / 'config').read_bytes(), 4: load_region_pilot()}
    configs.update({mode: load_tour_pilot(mode) for mode in range(5, 9)})
    for rate in args.rates:
        for mode in args.modes:
            case = out / f'{rate}-mission-{mode}'
            attempt = 1
            while case.exists():
                attempt += 1
                case = out / f'{rate}-mission-{mode}-attempt-{attempt}'
            case.mkdir()
            save = case / 'pilot'
            save.mkdir(exist_ok=True)
            (save / 'config').write_bytes(configs[mode])
            prefix = case / 'flight'
            command = [str(args.test.resolve()), str(adf), str(save), rate, str(mode), str(args.seconds), str(prefix)]
            if args.gun_only:
                command.append('gun')
            run = subprocess.run(command, cwd=ROOT, env=env, capture_output=True, text=True, timeout=240)
            (case / 'run.log').write_text(run.stdout + run.stderr)
            trace = prefix.with_suffix('.jsonl')
            endings = []
            gun_hits, gun_ammo = [], []
            if trace.exists():
                with trace.open() as source:
                    for line in source:
                        row = json.loads(line)
                        if row.get('finished') or 'cold_reload' in row:
                            endings.append(row)
                        if 'hits' in row:
                            gun_hits.append(row['hits'])
                            gun_ammo.append(row['gun'])
                compress(trace)
            case_result = dict(rate=rate, mode=mode, directory=str(case.relative_to(out)), returncode=run.returncode, initial_config_sha256=hashlib.sha256(configs[mode]).hexdigest(),
                               saved_config_sha256=sha(save / 'config'), input_sha256=sha(prefix.with_suffix('.e9k')), endings=endings, log=run.stdout.strip())
            if run.returncode == 0 and args.verify_playable and rate != 'legacy':
                finish = next(row for row in endings if row.get('finished'))
                case_result['actual'] = verify_playable(args.runner, adf, case, rate, configs[mode], finish, env)
            final = case / 'flight.final.dat'
            if final.exists():
                case_result['final_ram_sha256'] = sha(final)
                compress(final)
            case_result['passed'] = run.returncode == 0 and case_result.get('actual', {'passed': True})['passed']
            if args.gun_only:
                gun_used = bool(gun_hits and max(h[0] for h in gun_hits) - gun_hits[0][0] >= 3 and
                    max(h[1] for h in gun_hits) == gun_hits[0][1] and max(h[2] for h in gun_hits) == gun_hits[0][2] and
                    min(gun_ammo) < gun_ammo[0])
                case_result['gun_combat'] = dict(passed=gun_used,
                    hit_increments=[max(h[i] for h in gun_hits)-gun_hits[0][i] for i in range(3)] if gun_hits else [],
                    ammunition_consumed=gun_ammo[0]-min(gun_ammo) if gun_ammo else None)
                case_result['passed'] &= gun_used
            report['cases'].append(case_result)
            report['all_completed'] = all(c['passed'] for c in report['cases'])
            (out / 'qualification.json').write_text(json.dumps(report, indent=2) + '\n')
            print(f'{rate} mission {mode}: {"passed" if case_result["passed"] else "FAILED"}; {run.stdout.strip().splitlines()[-1:]}', flush=True)
    return 0 if report['all_completed'] else 1


if __name__ == '__main__':
    raise SystemExit(main())
