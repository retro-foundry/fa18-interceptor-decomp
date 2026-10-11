"""Exercise read-only presentation through each admitted mission setup."""
import argparse
import json
from pathlib import Path
import subprocess
import tempfile
from tour_pilot_fixture import ROOT, load_tour_result


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('--test', type=Path, required=True)
    parser.add_argument('--wide', action='store_true')
    parser.add_argument('--canvas', action='store_true')
    args = parser.parse_args()
    config, _ = load_tour_result()
    with tempfile.TemporaryDirectory(prefix='presentation-missions-', dir=ROOT / 'build') as directory:
        work = Path(directory)
        for mode in range(3, 9):
            save = work / str(mode)
            save.mkdir()
            (save / 'config').write_bytes(config)
            command = [str(args.test.resolve()), str(ROOT / 'local/media/fa18.adf'), str(save), str(mode)]
            if args.wide:
                command += ['--wide']
            if args.canvas:
                command += ['--canvas']
            result = subprocess.run(command, cwd=ROOT, capture_output=True, text=True,
                                    timeout=30)
            assert result.returncode == 0, (mode, result.stdout, result.stderr)
            print(f'Mode {mode}: {result.stdout.strip()}')


if __name__ == '__main__':
    main()
