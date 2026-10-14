"""Cold-load each completed desktop mission and select its ordinary successor."""
import argparse
import hashlib
import json
import os
from pathlib import Path
import subprocess

ROOT = Path(__file__).resolve().parents[2]


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('--report', type=Path, required=True)
    parser.add_argument('--runner', type=Path, required=True)
    args = parser.parse_args()
    report = json.loads(args.report.read_text())
    if hashlib.sha256(args.runner.read_bytes()).hexdigest() != report['runner_sha256']:
        raise ValueError('The runner differs from the completed-mission qualification')
    env = {k: v for k, v in os.environ.items() if not k.startswith(('FA18_', 'SDL_'))}
    env.update(SDL_AUDIODRIVER='dummy', SDL_VIDEODRIVER='dummy')
    work = args.report.resolve().parent
    controls = work / 'next-mission.e9k'
    controls.write_text('E9K_INPUT_V1\nF 1800 K 32 0 0 1\nF 1802 K 32 0 0 0\nF 3000 K 55 0 0 1\nF 3002 K 55 0 0 0\n')
    failed = False
    for case in report['cases']:
        if not case.get('actual', {}).get('passed'):
            failed = True
            continue
        directory = work / case['directory']
        save = directory / 'actual-pilot'
        before = (save / 'config').read_bytes()
        run = subprocess.run([str(args.runner.resolve()), '--headless', '--adf', str(ROOT / 'local/media/fa18.adf'),
                              '--timing', 'fixed', '--simulation-hz', case['rate'], '--demo-corrections', 'off',
                              '--save-dir', str(save), '--replay', str(controls), '--frames', '3004'],
                             cwd=ROOT, env=env, capture_output=True, text=True, timeout=30)
        (directory / 'next-mission.log').write_text(run.stdout + run.stderr)
        state = next((json.loads(line) for line in run.stdout.splitlines() if line.startswith('{')), None)
        wanted = case['mode'] + 1 if case['mode'] < 8 else 3
        unchanged = (save / 'config').read_bytes() == before
        passed = bool(run.returncode == 0 and state and state['mode'] == wanted and
                      state['screen'] == 'mode-intro' and state['stage'] == 'C0FECE' and unchanged and
                      state['host_replay_events'] == 4 and not any(state[key] for key in
                      ('postflight_resets', 'input_queued', 'host_replay_pending', 'cpu_emulation', 'chipset_emulation')))
        case['next_mission'] = dict(expected_mode=wanted, passed=passed, saved_file_unchanged=unchanged,
                                    returncode=run.returncode, canonical=state)
        failed |= not passed
        print(f'{case["rate"]} mission {case["mode"]} -> {wanted}: {"passed" if passed else "FAILED"}', flush=True)
    report['progression_completed'] = not failed
    args.report.write_text(json.dumps(report, indent=2) + '\n')
    return int(failed)


if __name__ == '__main__':
    raise SystemExit(main())
