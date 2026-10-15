"""Exercise actual scalar read/write rejection in isolated test processes."""
import argparse
import subprocess

parser = argparse.ArgumentParser(description=__doc__)
parser.add_argument('--executable', required=True)
args = parser.parse_args()
for case in range(12):
    result = subprocess.run([args.executable, '--guard', str(case)],
                            capture_output=True, text=True, timeout=10)
    if result.returncode == 0 or 'RTG attempted screen bitplane access:' not in result.stderr:
        raise SystemExit(f'Indexed scalar guard failed in case {case}: '
                         f'{result.returncode}\n{result.stdout}\n{result.stderr}')
print('All 12 indexed scalar reads/writes and boundary crossings hit the real owner guard')
