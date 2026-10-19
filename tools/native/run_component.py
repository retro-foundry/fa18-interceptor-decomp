"""Run an existing native component fixture with temporary passing captures."""
import argparse
import hashlib
import json
from pathlib import Path
import shutil
import subprocess

from capture_workspace import CaptureWorkspace

ROOT = Path(__file__).resolve().parents[2]


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('--test', type=Path, required=True)
    parser.add_argument('--out', type=Path, required=True)
    parser.add_argument('--pilot-fixture', choices=('region',),
                        help='Start @pilot with the sealed ordinarily earned pilot log')
    parser.add_argument('arguments', nargs=argparse.REMAINDER)
    args = parser.parse_args()
    assert args.out.resolve().is_relative_to(ROOT / 'build')
    arguments = args.arguments[1:] if args.arguments[:1] == ['--'] else args.arguments
    with CaptureWorkspace(args.out) as temporary:
        if args.pilot_fixture:
            from region_pilot_fixture import load_region_pilot
            pilot = temporary / 'pilot'
            pilot.mkdir()
            (pilot / 'config').write_bytes(load_region_pilot())
        command = [str(args.test.resolve())]
        for value in arguments:
            if value.startswith('@'):
                capture = (temporary / value[1:]).resolve()
                assert capture.is_relative_to(temporary.resolve())
                command.append(str(capture))
            else:
                command.append(value)
        try:
            result = subprocess.run(command, cwd=ROOT, capture_output=True, text=True, timeout=120)
        except subprocess.TimeoutExpired:
            shutil.copytree(temporary, args.out / 'failure', dirs_exist_ok=True)
            (args.out / 'report.json').write_text(json.dumps(dict(timeout=True, retained_case='failure'), indent=2) + '\n')
            raise
        (args.out / 'run.log').write_text(result.stdout + result.stderr)
        size = sum(p.stat().st_size for p in temporary.rglob('*') if p.is_file())
        report = dict(test_sha256=hashlib.sha256(args.test.read_bytes()).hexdigest(),
                      terminal_exit_code=result.returncode, capture_bytes=size,
                      capture_budget_mib=512, scope='Existing native fixture; no original CPU comparison')
        (args.out / 'report.json').write_text(json.dumps(report, indent=2) + '\n')
        if result.returncode or size > 512 * 1024 * 1024:
            retained = args.out / 'failure'
            shutil.copytree(temporary, retained, dirs_exist_ok=True)
            raise AssertionError('Native fixture failed or exceeded 512 MiB; see retained report/case')
    print('Native component passed; temporary RAM removed; report and output retained')


if __name__ == '__main__':
    main()
