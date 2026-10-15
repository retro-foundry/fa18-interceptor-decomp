"""Compare actual Amiga-32 raster/sky images with the host-wide implementation."""
import argparse
import hashlib
import subprocess

# Captured from 2e198d9's general scanner before the paired-row optimization.
# Canonical LF rows include image/material hashes and coverage for each case.
GENERIC_RASTER_SHA256 = '57fd2adfcbe69ac8846fa036325505f5e6d68d2b38994daf4030bd86ce607a63'

parser = argparse.ArgumentParser(description=__doc__)
parser.add_argument('--reference', required=True)
parser.add_argument('--amiga', required=True)
args = parser.parse_args()
images = []
for executable in (args.reference, args.amiga):
    result = subprocess.run([executable], capture_output=True, text=True, check=True, timeout=30)
    rows = result.stdout.splitlines()
    if len(rows) != 3501:
        raise SystemExit(f'Incomplete raster coverage: {len(rows)} of 3501 cases')
    digest = hashlib.sha256(('\n'.join(rows) + '\n').encode('ascii')).hexdigest()
    if digest != GENERIC_RASTER_SHA256:
        raise SystemExit(f'Raster differs from the pinned general-scanner oracle: {digest}')
    images.append(rows)
if images[0] != images[1]:
    differences = [(a, b) for a, b in zip(*images) if a != b]
    raise SystemExit(f'Amiga raster differs from reference: {differences}')
print('All 3501 polygon, line, sky/background, concave/intersecting, mask and suppressed-raster cases match the general-scanner oracle in both math modes')
