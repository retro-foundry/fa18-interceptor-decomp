"""Compare actual Amiga-32 raster/sky images with the host-wide implementation."""
import argparse
import subprocess

parser = argparse.ArgumentParser(description=__doc__)
parser.add_argument('--reference', required=True)
parser.add_argument('--amiga', required=True)
args = parser.parse_args()
images = []
for executable in (args.reference, args.amiga):
    result = subprocess.run([executable], capture_output=True, text=True, check=True, timeout=30)
    rows = result.stdout.splitlines()
    if len(rows) != 1453:
        raise SystemExit(f'Incomplete raster coverage: {len(rows)} of 1453 cases')
    images.append(rows)
if images[0] != images[1]:
    differences = [(a, b) for a, b in zip(*images) if a != b]
    raise SystemExit(f'Amiga raster differs from reference: {differences}')
print('All 1453 polygon, line, fog-sky and live sea/sky background images, materials and coverage results match exactly')
