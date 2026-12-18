"""Package an audited Amiga build without original game media or user data."""
from __future__ import annotations

import argparse
import hashlib
import json
from pathlib import Path
import stat
from zipfile import ZIP_DEFLATED, ZipFile, ZipInfo

from amiga_fast_ram import audit as audit_fast_ram
from build_amiga import AMIGA_RTG_VERSION, ROOT


VARIANTS = (
    ('RTG', '68020', 'rtg', 'StartFA18', 'StartDemo'),
    ('RTG-040', '68040', 'rtg', 'StartRTG040', 'StartDemoRTG040'),
    ('RTG-060', '68060', 'rtg', 'StartRTG060', 'StartDemoRTG060'),
    ('AGA-040', '68040', 'aga040', 'StartAGA040', 'StartDemoAGA040'),
    ('AGA-060', '68060', 'aga060', 'StartAGA060', 'StartDemoAGA060'),
)


def digest(data):
    return hashlib.sha256(data).hexdigest()


def package(directory, reports, output):
    """Require matching build reports and construct an explicit public file set."""
    by_target = {}
    for path in reports:
        report = json.loads(path.read_text(encoding='utf-8'))
        target = report['target']
        if target in by_target:
            raise ValueError(f'Duplicate build report: {target}')
        by_target[target] = report
    variants = [variant for variant in VARIANTS
                if f'm68k-amigaos-{variant[1]}-softfloat-{variant[2]}' in by_target]
    if len(by_target) != 1 or len(variants) != 1:
        raise ValueError('Supply one current build report for the Amiga variant being packaged')
    files, builds = {}, []
    for label, cpu, backend, start, demo in variants:
        name = f'FA18-{label}-{AMIGA_RTG_VERSION}'
        report = by_target[f'm68k-amigaos-{cpu}-softfloat-{backend}']
        data = (directory / name).read_bytes()
        if report['version'] != AMIGA_RTG_VERSION or report['executable_sha256'] != digest(data):
            raise ValueError(f'{name}: version or executable hash differs from its build report')
        display_rate = {'pal': 50, 'ntsc': 60} if backend.startswith('aga') else 60
        if (report['video']['simulation_hz'] != display_rate or
                report['video']['presentation_hz'] != display_rate):
            raise ValueError(f'{name}: build report does not target full display cadence')
        fast_ram = audit_fast_ram(directory / name)
        if report['fast_ram'][name] != fast_ram:
            raise ValueError(f'{name}: Fast RAM audit differs from its build report')
        arithmetic = report['arithmetic']
        if (arithmetic['software_64_bit_references'] or
                arithmetic['double_precision_library_references'] or
                arithmetic['game_integer_bits'] != 32):
            raise ValueError(f'{name}: arithmetic audit failed')
        files[name] = (data, 0o755)
        for launcher, extra in ((start, ''), (demo, ' --demo')):
            content = (directory / launcher).read_bytes()
            expected_script = (f'Stack 262144\nFA18:{name} --adf FA18:fa18.adf '
                               f'--save-dir FA18:saves{extra}\n').encode('ascii')
            if content != expected_script:
                raise ValueError(f'{launcher}: launch script differs from the current build')
            files[launcher] = (content, 0o755)
        # Deliberately omit compiler paths, local profiles and logs.
        builds.append({'executable': name, 'cpu': cpu, 'display': backend,
                       'sha256': digest(data), 'bytes': len(data),
                       'core_compiler': 'GCC with LTO' if report.get('gcc_core', {}).get('lto') else
                                        'GCC' if 'gcc_core' in report else 'vbcc',
                       'simulation_hz': report['video']['simulation_hz'],
                       'rtg_display_hz_options': report['video']['rtg_display_hz_options'],
                       'fast_ram': fast_ram,
                       'arithmetic': {key: arithmetic[key] for key in
                                      ('objects_checked', 'software_64_bit_references',
                                       'double_precision_library_references', 'game_integer_bits')}})
    readme = (ROOT / 'docs/amiga-release-readme.txt').read_text(encoding='ascii')
    variant_label = 'RTG-020' if label == 'RTG' else label
    replacements = {'VERSION': AMIGA_RTG_VERSION, 'VARIANT': variant_label,
                    'CPU': cpu if cpu == '68060' else cpu + '+', 'START': start, 'DEMO': demo}
    for key, value in replacements.items():
        readme = readme.replace(f'@{key}@', value)
    files['ReadMe.txt'] = (readme.encode('ascii'), 0o644)
    nfo = (ROOT / 'docs/amiga-release.nfo').read_text(encoding='ascii')
    for key, value in replacements.items():
        nfo = nfo.replace(f'@{key}@', value)
    files['FA18.NFO'] = (nfo.encode('ascii'), 0o644)
    files['Kalms-C2P-ReadMe.txt'] = ((ROOT / 'src/platform/kalms_c2p/upstream-readme.txt').read_bytes(), 0o644)
    manifest = {'version': AMIGA_RTG_VERSION, 'game_media_included': False,
                'game_media': {'file': 'fa18.adf', 'required': True, 'supplied_by': 'user'},
                'builds': builds}
    files['Manifest.json'] = ((json.dumps(manifest, indent=2) + '\n').encode('ascii'), 0o644)
    checksums = ''.join(f'{digest(data)}  {name}\n' for name, (data, _) in sorted(files.items()))
    files['SHA256SUMS'] = (checksums.encode('ascii'), 0o644)
    output.parent.mkdir(parents=True, exist_ok=True)
    prefix = f'FA18-{AMIGA_RTG_VERSION}-Amiga-{variant_label}/'
    # Fixed timestamps and ordering make identical inputs produce identical ZIPs.
    with ZipFile(output, 'x', compression=ZIP_DEFLATED, compresslevel=9) as archive:
        for name, (data, mode) in sorted(files.items()):
            entry = ZipInfo(prefix + name, (1980, 1, 1, 0, 0, 0))
            entry.create_system = 3
            entry.external_attr = (stat.S_IFREG | mode) << 16
            archive.writestr(entry, data, compress_type=ZIP_DEFLATED, compresslevel=9)
        saves = ZipInfo(prefix + 'saves/', (1980, 1, 1, 0, 0, 0))
        saves.create_system = 3
        saves.external_attr = ((stat.S_IFDIR | 0o755) << 16) | 0x10
        archive.writestr(saves, b'')
    with ZipFile(output) as archive:
        if archive.testzip() is not None:
            raise ValueError(f'ZIP integrity check failed: {output}')
    return {'archive': str(output.resolve()), 'sha256': digest(output.read_bytes()),
            'bytes': output.stat().st_size, 'executables': len(builds), 'entries': len(files) + 1}


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('--input', required=True, type=Path, help='Directory containing the current build')
    parser.add_argument('--report', required=True, action='append', type=Path, help='Build report for the selected variant')
    parser.add_argument('--output', required=True, type=Path, help='New ZIP path; existing archives are preserved')
    args = parser.parse_args()
    print(json.dumps(package(args.input, args.report, args.output), indent=2))


if __name__ == '__main__':
    main()
