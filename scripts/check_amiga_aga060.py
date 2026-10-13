"""Prepare an isolated AGA/060 WinUAE check; never write the supplied OS disk.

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
from build_amiga import core_sources

ROOT = Path(__file__).resolve().parents[1]
WORK = ROOT / 'build/amiga-aga060-test'
OUTPUT = ROOT / 'build/amiga-rtg'


def verify():
    records = {}
    for name in ('aga-check.log', 'rtg-state.log', 'aga-state.log', 'aga-title.log',
                 'aga-demo.log', 'aga-fog.log', 'rtg-demo.log'):
        text = (WORK / name).read_text()
        if name == 'aga-check.log':
            assert 'AGA check result: 0' in text, text
            cycles = re.findall(r'AGA close cycle \d+: Chip (\d+) bytes', text)
            assert len(cycles) == 3 and cycles[1] == cycles[2], cycles
        else:
            record = json.loads(next(line for line in text.splitlines() if line.startswith('{')))
            assert record['result'] == 0 and record['heap_violations'] == 0, (name, record)
            records[name] = record
            if name in ('aga-title.log', 'aga-demo.log', 'aga-fog.log', 'rtg-demo.log'):
                assert '320x200' in text and '60 Hz, interpolated' in text
                audio = re.search(r'Paula: (\d+) waveform submissions', text)
                assert audio and int(audio[1]) > 0
    assert (WORK / 'rtg-state.bin').read_bytes() == (WORK / 'aga-state.bin').read_bytes()
    assert records['aga-demo.log']['ram_sha256'] == records['aga-fog.log']['ram_sha256']
    assert 'atmosphere images' in (WORK / 'aga-fog.log').read_text()
    fog = re.search(r'; (\d+) atmosphere images', (WORK / 'aga-fog.log').read_text())
    assert fog and int(fog[1]) > 0
    source = json.loads((WORK / 'source.json').read_text())
    assert hashlib.sha256(Path(source['disk']).read_bytes()).hexdigest() == source['sha256']
    report = {'c2p_and_screen': 'passed; 8 converter comparisons, 360 flips, stable Chip after warmup',
              'headless_state': 'byte-identical RTG/AGA, 1000 demo ticks',
              'title_demo_fog_audio_exit': 'passed', 'original_os_disk': 'unchanged',
              'hardware_performance': 'not qualified',
              'executables': {name: hashlib.sha256((OUTPUT / name).read_bytes()).hexdigest()
                              for name in ('FA18-RTG-0.9.0', 'FA18-AGA-060-0.9.0')}}
    (WORK / 'qualification.json').write_text(json.dumps(report, indent=2) + '\n')
    subprocess.run([sys.executable, str(ROOT / 'scripts/prune_build_artifacts.py'),
                    '--keep', str(WORK)], check=True)
    print(json.dumps(report, indent=2))


def main():
    p = argparse.ArgumentParser(description=__doc__)
    p.add_argument('--verify', action='store_true')
    p.add_argument('--rebuild-check', action='store_true', help='Rebuild only the check executable for an existing isolated test')
    p.add_argument('--vbcc-root', type=Path)
    p.add_argument('--profile', type=Path)
    p.add_argument('--workbench-hdf', type=Path)
    args = p.parse_args()
    if args.verify:
        verify(); return
    if not args.vbcc_root or (not args.rebuild_check and not all((args.profile, args.workbench_hdf))):
        p.error('preparation requires --vbcc-root, --profile and --workbench-hdf')
    WORK.mkdir(parents=True, exist_ok=True)
    disk = WORK / 'System-test.hdf'
    if disk.exists() and not args.rebuild_check:
        p.error(f'isolated disk already exists: {disk}; use a fresh test directory')
    vbcc = args.vbcc_root.resolve()
    env = dict(os.environ, VBCC=str(vbcc))
    env['PATH'] = str(vbcc / 'bin') + os.pathsep + env.get('PATH', '')
    env['TEMP'] = env['TMP'] = str(WORK)
    vc = vbcc / 'bin/vc.exe'
    flags = ['+aos68k', '-c99', '-O2', '-cpu=68060', '-DFA18_NATIVE', '-DFA18_AMIGA',
             '-DFA18_COMPACT_VIDEO', '-DFA18_AMIGA_AGA060', '-I' + str(ROOT / 'src'),
             '-I' + str(vbcc / 'targets/m68k-amigaos/include'),
             '-I' + str(vbcc / 'NDK_3.5/Include/INCLUDE_H')]
    obj = WORK / 'aga-test.o'
    subprocess.run([str(vc), *flags, '-c', 'tools/native/native_amiga_aga_test.c', '-o=' + str(obj)],
                   cwd=ROOT, env=env, check=True)
    build = ROOT / 'build/amiga-aga060-obj'
    objects = [build / source.relative_to(ROOT / 'src').with_suffix('.o') for source in core_sources()]
    objects += [build / name for name in
                ('platform/file_io_amiga.o', 'render/atmosphere.o', 'generated/atmosphere_assets.o',
                 'platform/amiga_aga.o', 'platform/aga_video.o', 'c2p1x1_5_c5_060.o', 'c2p1x1_8_c5_040.o')]
    subprocess.run([str(vc), '+aos68k', '-cpu=68060', str(obj), *map(str, objects),
                    '-lmieee', '-lamiga', '-o=' + str(WORK / 'AgaCheck')], cwd=ROOT, env=env, check=True)
    if args.rebuild_check:
        return
    (WORK / 'source.json').write_text(json.dumps({'disk': str(args.workbench_hdf.resolve()),
        'sha256': hashlib.sha256(args.workbench_hdf.read_bytes()).hexdigest()}, indent=2))
    shutil.copy2(args.workbench_hdf, disk)
    for name, fog in [('original', '0'), ('fog', '1')]:
        folder = WORK / name;folder.mkdir(exist_ok=True)
        (folder / 'graphics').write_text(fog)
    startup = WORK / 'startup-sequence'
    startup.write_text('''C:SetPatch QUIET
Assign ENV: RAM:
Assign T: RAM:
DEVS:Monitors/uaegfx
Stack 262144
FailAt 21
FA18TEST:AgaCheck >FA18TEST:aga-check.log
FA18:FA18-RTG-0.9.0 --headless --demo --frames 1000 --save-dir FA18TEST:original --log FA18TEST:rtg-state.log --data-out FA18TEST:rtg-state.bin >NIL:
FA18:FA18-AGA-060-0.9.0 --headless --demo --frames 1000 --save-dir FA18TEST:original --log FA18TEST:aga-state.log --data-out FA18TEST:aga-state.bin >NIL:
FA18:FA18-AGA-060-0.9.0 --frames 150 --save-dir FA18TEST:original --log FA18TEST:aga-title.log >NIL:
FA18:FA18-AGA-060-0.9.0 --demo --frames 1000 --save-dir FA18TEST:original --log FA18TEST:aga-demo.log >NIL:
FA18:FA18-AGA-060-0.9.0 --demo --frames 1000 --save-dir FA18TEST:fog --log FA18TEST:aga-fog.log >NIL:
FA18:FA18-RTG-0.9.0 --demo --frames 150 --save-dir FA18TEST:original --log FA18TEST:rtg-demo.log >NIL:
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
filesystem2=rw,DH2:FA18TEST:{WORK},-128
'''
    text = re.sub(r'^(?:hardfile2|uaehf\d+|filesystem2)=.*\n?', '', text, flags=re.M)
    settings = {'cpu_model': '68060', 'cpu_type': '68060', 'fpu_model': '68060', 'chipset': 'aga',
                'chipmem_size': '4', 'use_gui': 'no', 'win32.start_minimized': 'true',
                'win32.iconified_pause': 'false', 'win32.inactive_pause': 'false',
                'win32.active_not_captured_pause': 'false', 'win32.screenshot_dir': str(WORK)}
    for key, value in settings.items():
        text = re.sub(r'^' + re.escape(key) + r'=.*\n?', '', text, flags=re.M)
        text += f'\n{key}={value}\n'
    (WORK / 'test.uae').write_text(text + '\n' + mounts, encoding='utf-8', newline='\n')
    print(f'Isolated WinUAE profile: {WORK / "test.uae"}')


if __name__ == '__main__':
    main()
