"""Complete ordinary 25/30 Hz missions through the indexed Amiga game path.

Starting logs were earned in recorded ordinary play. Only keyboard input
enters each flight; the game must award, save and cold-load its own result.
The final-mission pilot uses guns at 30 Hz and missiles at 25 Hz. These are
validation tactics, never linked into the playable game.
"""
import argparse
import gzip
import hashlib
import json
from pathlib import Path
import subprocess

ROOT = Path(__file__).resolve().parents[2]


def digest(data):
    return hashlib.sha256(data).hexdigest()


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('--runner', type=Path, required=True)
    parser.add_argument('--out', type=Path, required=True)
    args = parser.parse_args()
    runner = args.runner.resolve()
    output = args.out.resolve()
    assert output.is_relative_to(ROOT / 'build')
    attempt = 1
    while output.exists():
        attempt += 1
        output = args.out.resolve().with_name(args.out.name + f'-attempt-{attempt}')
    output.mkdir(parents=True)
    fixture = ROOT / 'tools/native/fixtures/desktop-missions-60-missile-damping/qualification.json'
    reference = json.loads(fixture.read_text())
    adf = ROOT / 'local/media/fa18.adf'
    assert digest(adf.read_bytes()) == reference['adf_sha256']
    report = dict(schema=1, indexed=True, demo_guidance=False, flight_state_seeded=False,
                  runner_sha256=digest(runner.read_bytes()), fixture_sha256=digest(fixture.read_bytes()), cases=[])
    for rate in (25, 30):
        for entry in reference['cases']:
            mode = entry['mode']
            case = output / f'{rate}-{mode}'
            pilot = case / 'pilot'
            pilot.mkdir(parents=True)
            initial = bytes.fromhex(entry['initial_config_hex'])
            assert len(initial) == 78 and digest(initial) == entry['initial_config_sha256']
            (pilot / 'config').write_bytes(initial)
            command = [str(runner), str(adf), str(pilot), str(rate), str(mode), '3600', str(case / 'flight')]
            gun = rate == 30 and mode == 8
            if gun:
                command.append('gun')
            result = subprocess.run(command, cwd=ROOT, capture_output=True, text=True, timeout=180)
            (case / 'console.log').write_text(result.stdout + result.stderr)
            rows = [json.loads(line) for line in (case / 'flight.jsonl').read_text().splitlines()]
            assert rows[0]['indexed'], 'Mission check requires FA18_COMPACT_VIDEO'
            finish = next(row for row in rows if row.get('finished'))
            passed = result.returncode == 0 and finish['success'] and rows[-1]['cold_reload']
            record = dict(rate=rate, mode=mode, amiga_abi=rows[0]['amiga_abi'], weapon_strategy='gun' if gun else 'normal', passed=passed,
                          ending=finish, input_sha256=digest((case / 'flight.e9k').read_bytes()),
                          earned_save_sha256=digest((pilot / 'config').read_bytes()))
            report['cases'].append(record)
            for path in (case / 'flight.jsonl', case / 'flight.final.dat'):
                if path.exists():
                    data = path.read_bytes()
                    compressed = path.with_suffix(path.suffix + '.gz')
                    compressed.write_bytes(gzip.compress(data, mtime=0))
                    assert gzip.decompress(compressed.read_bytes()) == data
                    path.unlink()
            (output / 'report.json').write_text(json.dumps(report, indent=2) + '\n')
            print(f'{rate} Hz mission {mode}: {"passed" if passed else "FAILED"}', flush=True)
    assert digest(adf.read_bytes()) == reference['adf_sha256']
    assert all(case['passed'] for case in report['cases']), output / 'report.json'
    print('Twelve ordinary Amiga mission completions, landings, earned saves and cold reloads passed')


if __name__ == '__main__':
    main()
