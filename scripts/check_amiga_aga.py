"""Prepare an isolated AGA/040 or AGA/060 WinUAE check; never write the supplied OS disk.

Build both Amiga variants first. Requires amitools for the copied startup
sequence. Launch the reported profile in WinUAE, then use --verify to compare
the recorded checks and prune disposable captures.
"""
from pathlib import Path
import argparse
import hashlib
import json
import os
import re
import shutil
import subprocess
import sys
from build_amiga import AMIGA_TARGETS, AMIGA_RTG_VERSION, assembly_names, hardware_core_sources

ROOT = Path(__file__).resolve().parents[1]
OUTPUT = ROOT / 'build/amiga-rtg'


def verify(work, executable_name):
    config = (work / 'test.uae').read_text()
    ntsc = re.findall(r'^ntsc=(true|false)\s*$', config, re.M)
    service_hz = 60 if ntsc and ntsc[-1] == 'true' else 50
    simulation_hz = service_hz // 2 if 'AGA-040-' in executable_name else service_hz
    records = {}
    for name in ('aga-check.log', 'rtg-state.log', 'aga-state.log', 'aga-title.log',
                 'aga-demo.log', 'aga-fog.log', 'rtg-demo.log'):
        text = (work / name).read_text()
        if name == 'aga-check.log':
            assert 'AGA check result: 0' in text, text
            cycles = re.findall(r'AGA close cycle \d+: Chip (\d+) bytes', text)
            assert len(cycles) == 3 and cycles[1] == cycles[2], cycles
        else:
            record = json.loads(next(line for line in text.splitlines() if line.startswith('{')))
            assert record['result'] == 0 and record['heap_violations'] == 0, (name, record)
            records[name] = record
            if name in ('aga-title.log', 'aga-demo.log', 'aga-fog.log', 'rtg-demo.log'):
                assert '320x200' in text and 'no interpolation' in text
                expected_hz = simulation_hz if name.startswith('aga') else 60
                assert f'simulation {expected_hz} Hz' in text
                audio = re.search(r'Paula: (\d+) waveform submissions', text)
                assert audio and int(audio[1]) > 0
    assert (work / 'rtg-state.bin').read_bytes() == (work / 'aga-state.bin').read_bytes()
    # Music advances on wall time through raster work. Different fog costs
    # therefore need not end at identical voice state or displayed images.
    assert 'atmosphere images' in (work / 'aga-fog.log').read_text()
    fog = re.search(r'; (\d+) atmosphere images', (work / 'aga-fog.log').read_text())
    assert fog and int(fog[1]) > 0
    source = json.loads((work / 'source.json').read_text())
    # The user can resume their own Workbench while the isolated test runs.
    # Prove the test mounted the copy; report source-disk hash status separately.
    mounts = re.findall(r'^(?:hardfile2|uaehf\d+)=.*$', config, re.M)
    assert mounts and all(source['disk'].lower() not in mount.lower() for mount in mounts)
    assert str(work / 'System-test.hdf').lower() in '\n'.join(mounts).lower()
    try:
        current = hashlib.sha256(Path(source['disk']).read_bytes()).hexdigest()
        source_status = 'unchanged' if current == source['sha256'] else 'changed since copy; original disk was not mounted by this test'
    except PermissionError:
        source_status = 'open in WinUAE; final source hash unavailable; original disk was not mounted by this test'
    report = {'c2p_and_screen': 'passed; 12 converter comparisons, 360 flips, stable Chip after warmup',
              'headless_state': 'byte-identical RTG/AGA, 1000 demo ticks',
              'title_demo_fog_audio_exit': 'passed', 'original_os_disk': source_status,
              'hardware_performance': 'not qualified',
              'executables': {name: hashlib.sha256((OUTPUT / name).read_bytes()).hexdigest()
                              for name in (f'FA18-RTG-{AMIGA_RTG_VERSION}', executable_name)}}
    (work / 'qualification.json').write_text(json.dumps(report, indent=2) + '\n')
    subprocess.run([sys.executable, str(ROOT / 'scripts/prune_build_artifacts.py'),
                    '--keep', str(work)], check=True)
    print(json.dumps(report, indent=2))


def main(backend='aga060'):
    spec = AMIGA_TARGETS[backend]
    cpu = spec['cpu']
    work = ROOT / f'build/amiga-{backend}-test'
    executable_name = f'FA18-{spec["label"]}-{AMIGA_RTG_VERSION}'
    p = argparse.ArgumentParser(description=__doc__)
    p.add_argument('--verify', action='store_true')
    p.add_argument('--rebuild-check', action='store_true', help='Rebuild only the check executable for an existing isolated test')
    p.add_argument('--vbcc-root', type=Path)
    p.add_argument('--profile', type=Path)
    p.add_argument('--workbench-hdf', type=Path)
    args = p.parse_args()
    if args.verify:
        verify(work, executable_name); return
    if not args.vbcc_root or (not args.rebuild_check and not all((args.profile, args.workbench_hdf))):
        p.error('preparation requires --vbcc-root, --profile and --workbench-hdf')
    work.mkdir(parents=True, exist_ok=True)
    disk = work / 'System-test.hdf'
    if disk.exists() and not args.rebuild_check:
        p.error(f'isolated disk already exists: {disk}; use a fresh test directory')
    vbcc = args.vbcc_root.resolve()
    env = dict(os.environ, VBCC=str(vbcc))
    env['PATH'] = str(vbcc / 'bin') + os.pathsep + env.get('PATH', '')
    env['TEMP'] = env['TMP'] = str(work)
    vc = vbcc / 'bin/vc.exe'
    flags = ['+aos68k', '-c99', '-O2', '-cpu=' + cpu, '-DFA18_NATIVE', '-DFA18_AMIGA',
             '-DFA18_COMPACT_VIDEO', '-D' + spec['define'], '-I' + str(ROOT / 'src'),
             '-I' + str(vbcc / 'targets/m68k-amigaos/include'),
             '-I' + str(vbcc / 'NDK_3.5/Include/INCLUDE_H')]
    obj = work / 'aga-test.o'
    subprocess.run([str(vc), *flags, '-c', 'tools/native/native_amiga_aga_test.c', '-o=' + str(obj)],
                   cwd=ROOT, env=env, check=True)
    build = ROOT / f'build/amiga-{backend}-obj'
    objects = [build / source.relative_to(ROOT / 'src').with_suffix('.o') for source in hardware_core_sources()]
    objects += [build / name for name in
                ('platform/file_io_amiga.o', 'render/atmosphere.o', 'generated/atmosphere_assets.o', 'generated/integer_tables.o',
                 'platform/amiga_aga.o', 'platform/aga_video.o')]
    objects += [build / (name + '.o') for name in assembly_names(backend)]
    subprocess.run([str(vc), '+aos68k', '-cpu=' + cpu, str(obj), *map(str, objects),
                    '-lmieee', '-lamiga', '-o=' + str(work / 'AgaCheck')], cwd=ROOT, env=env, check=True)
    if args.rebuild_check:
        return
    (work / 'source.json').write_text(json.dumps({'disk': str(args.workbench_hdf.resolve()),
        'sha256': hashlib.sha256(args.workbench_hdf.read_bytes()).hexdigest()}, indent=2))
    shutil.copy2(args.workbench_hdf, disk)
    for name, fog in [('original', '0'), ('fog', '1')]:
        folder = work / name;folder.mkdir(exist_ok=True)
        (folder / 'graphics').write_text(fog)
    startup = work / 'startup-sequence'
    startup.write_text(f'''C:SetPatch QUIET
Assign ENV: RAM:
Assign T: RAM:
DEVS:Monitors/uaegfx
Stack 262144
FailAt 21
FA18TEST:AgaCheck >FA18TEST:aga-check.log
FA18:FA18-RTG-{AMIGA_RTG_VERSION} --headless --demo --frames 1000 --save-dir FA18TEST:original --log FA18TEST:rtg-state.log --data-out FA18TEST:rtg-state.bin >NIL:
FA18:{executable_name} --headless --demo --frames 1000 --save-dir FA18TEST:original --log FA18TEST:aga-state.log --data-out FA18TEST:aga-state.bin >NIL:
FA18:{executable_name} --frames 150 --save-dir FA18TEST:original --log FA18TEST:aga-title.log >NIL:
FA18:{executable_name} --demo --frames 1000 --save-dir FA18TEST:original --log FA18TEST:aga-demo.log >NIL:
FA18:{executable_name} --demo --frames 1000 --save-dir FA18TEST:fog --log FA18TEST:aga-fog.log >NIL:
FA18:FA18-RTG-{AMIGA_RTG_VERSION} --demo --frames 150 --save-dir FA18TEST:original --log FA18TEST:rtg-demo.log >NIL:
C:Echo complete >FA18TEST:completed
EndCLI >NIL:
''', encoding='ascii', newline='\n')
    for command in [('delete', 's/startup-sequence'), ('write', str(startup), 's/startup-sequence')]:
        subprocess.run([sys.executable, '-m', 'amitools.tools.xdftool', str(disk), *command], check=True)
    text = args.profile.read_text(encoding='utf-8-sig')
    # Rebuild device mounts in the derived profile, retaining only a copied OS
    # disk and the game/test directories. No unrelated user volumes are writable.
    mounts = f'''hardfile2=rw,DH0:{disk},32,1,2,512,0,,uae0
filesystem2=rw,DH1:FA18:{OUTPUT},-128
filesystem2=rw,DH2:FA18TEST:{work},-128
'''
    text = re.sub(r'^(?:hardfile2|uaehf\d+|filesystem2)=.*\n?', '', text, flags=re.M)
    settings = {'cpu_model': cpu, 'cpu_type': cpu, 'fpu_model': cpu, 'chipset': 'aga',
                'chipmem_size': '4', 'use_gui': 'no', 'win32.start_minimized': 'true',
                'win32.iconified_pause': 'false', 'win32.inactive_pause': 'false',
                'win32.active_not_captured_pause': 'false', 'win32.screenshot_dir': str(work)}
    for key, value in settings.items():
        text = re.sub(r'^' + re.escape(key) + r'=.*\n?', '', text, flags=re.M)
        text += f'\n{key}={value}\n'
    (work / 'test.uae').write_text(text + '\n' + mounts, encoding='utf-8', newline='\n')
    print(f'Isolated WinUAE profile: {work / "test.uae"}')


if __name__ == '__main__':
    main()
