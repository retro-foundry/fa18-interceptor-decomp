"""Shared native Amiga build and directory packaging for RTG and AGA/060."""
from __future__ import annotations

import argparse
from concurrent.futures import ThreadPoolExecutor, as_completed
import hashlib
import json
import os
from pathlib import Path
import re
import shutil
import subprocess
import sys
from amiga_math_audit import audit as audit_math
from amiga_fast_ram import linker_config, audit as audit_fast_ram
from urllib.request import urlopen

ROOT = Path(__file__).resolve().parents[1]
AMIGA_RTG_VERSION = '1.0.0'
AMIGA_TARGETS = {
    'rtg': {'cpu': '68020', 'label': 'RTG'},
    'aga060': {'cpu': '68060', 'label': 'AGA-060', 'define': 'FA18_AMIGA_AGA060',
               'c2p': 'c2p1x1_5_c5_060'},
    'aga040': {'cpu': '68040', 'label': 'AGA-040', 'define': 'FA18_AMIGA_AGA040',
               'c2p': 'c2p1x1_6_c5_040'},
}
SDK_ARCHIVES = (
    ('CGraphX-DevKit.lha', 'https://aminet.net/dev/misc/CGraphX-DevKit.lha',
     'dd2610649a692863dc27bbce595520b0ee269a03e03f73a8858396127df0fb0c'),
)


def sdk_headers(directory):
    """Keep third-party headers/archives local, with pinned source identities."""
    import lhafile
    directory.mkdir(parents=True, exist_ok=True)
    include = directory / 'include'
    for name, url, digest in SDK_ARCHIVES:
        archive = directory / name
        if not archive.is_file():
            print(f'Downloading {name}', flush=True)
            with urlopen(url, timeout=60) as response:
                archive.write_bytes(response.read())
        if hashlib.sha256(archive.read_bytes()).hexdigest() != digest:
            raise SystemExit(f'SDK archive hash mismatch: {archive}; expected {digest}')
        data = lhafile.Lhafile(str(archive))
        wanted = ('cybergraphx/cybergraphics.h', 'clib/cybergraphics_protos.h')
        for relative in wanted:
            matches = [n for n in data.namelist() if n.replace('\\', '/').endswith('/' + relative)]
            if len(matches) != 1:
                raise SystemExit(f'{name}: expected one {relative}, found {len(matches)}')
            target = include / relative
            target.parent.mkdir(parents=True, exist_ok=True)
            content = data.read(matches[0])
            if not target.is_file() or target.read_bytes() != content:
                target.write_bytes(content)
    return include


def core_sources():
    manifest = (ROOT / 'src/core_sources.cmake').read_text()
    body = re.fullmatch(r'\s*(?:#[^\n]*\n)*set\(FA18_CORE_SOURCES\s+([^)]*)\)\s*', manifest)
    if not body:
        raise SystemExit('Unsupported src/core_sources.cmake syntax')
    sources = body[1].split()
    if len(sources) != len(set(sources)) or any(not re.fullmatch(r'[\w/]+\.c', s) for s in sources):
        raise SystemExit('Invalid/duplicate core source paths')
    return [ROOT / 'src' / name for name in sources]


def hardware_core_sources():
    omitted = {
               'diagnostics/replay.c', 'diagnostics/frame_capture.c',
               'diagnostics/flight_trace.c', 'diagnostics/audio_trace.c',
               'diagnostics/lockstep_dump.c', 'diagnostics/game_data_layout.c',
               'diagnostics/practice_bot.c', 'diagnostics/model_viewer.c'}
    return [s for s in core_sources() if s.relative_to(ROOT / 'src').as_posix() not in omitted]


def winuae_config(profile, executable, output, target='rtg'):
    original = profile.read_bytes()
    text = original.decode('utf-8-sig')
    if re.search(r'^filesystem2=.*:FA18:', text, re.M | re.I):
        raise SystemExit('The source profile already has a FA18: mount; select a profile without one')
    used = set(re.findall(r'^(?:filesystem2|hardfile2)=[^,]+,([^:]+):', text, re.M))
    device = next(f'DH{i}' for i in range(100) if f'DH{i}' not in used)
    spec = AMIGA_TARGETS[target]
    aga = target != 'rtg'
    if aga and not (re.search(r'^cpu_model=' + spec['cpu'] + r'\s*$', text, re.M) and
                    re.search(r'^chipset=aga\s*$', text, re.M)):
        raise SystemExit(f'Use a working AGA/{spec["cpu"]} Workbench profile, with its CPU support libraries installed')
    derived = output / (f'FA18-{spec["label"]}.uae' if aga else 'FA18-A1200.uae')
    pixel_settings = '' if aga else ('gfx_filter_autoscale_rtg=resize\n'
                      'gfx_filter_bilinear_rtg=false\n'
                      'win32.rtg_scale_allow=false\n'
                      'win32.rtg_scale_nonsquarepixels=false\n')
    derived.write_text(text.rstrip() + f'\nfilesystem2=rw,{device}:FA18:{output.resolve()},-128\n' + pixel_settings,
                       encoding='utf-8', newline='')
    if executable:
        if not executable.is_file():
            raise SystemExit(f'Missing WinUAE executable: {executable}')
        launcher = f'Launch-WinUAE-{spec["label"].replace("-", "")}.cmd' if aga else 'Launch-WinUAE.cmd'
        (output / launcher).write_text(
            f'@echo off\r\n"{executable.resolve()}" -f "%~dp0{derived.name}" -s use_gui=no\r\n', encoding='utf-8', newline='')
    return {'source_config': str(profile.resolve()), 'source_config_sha256': hashlib.sha256(original).hexdigest(),
            'derived_config': str(derived), 'derived_config_sha256': hashlib.sha256(derived.read_bytes()).hexdigest(),
            'device': device, 'volume': 'FA18'}


def assembly_names(backend):
    if backend == 'rtg':
        return ()
    return ('c2p1x1_4_c5_gen', AMIGA_TARGETS[backend]['c2p'], 'c2p1x1_8_c5_040') + (
        ('c2p_040_init_adapter',) if backend == 'aga040' else ())


def main(backend="rtg"):
    spec = AMIGA_TARGETS[backend]
    aga = backend != 'rtg'
    cpu, label = spec['cpu'], spec['label']
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('--arithmetic-check', action='store_true',
                        help='Also build the target integer division check')
    parser.add_argument('--demo-check', action='store_true',
                        help='Also build the full recorded-demo outcome check using the linked game core')
    parser.add_argument('--platform-check', action='store_true',
                        help='Also build target clock/record ABI, mission callbacks and RTG or AGA pixel checks')
    parser.add_argument('--display-benchmark', action='store_true',
                        help='Also build empty-screen, cockpit and full-frame platform measurements')
    parser.add_argument('--vbcc-root', type=Path, help='vbcc installation (or VBCC environment variable)')
    parser.add_argument('--gcc-root', type=Path,
                        help='Optional m68k-amiga-elf GCC prefix for the game core; OS/CRT boundaries use vbcc')
    parser.add_argument('--gcc-profile', type=Path,
                        help='Optional checked target arc dataset for the GCC RTG-040 or RTG-060 core')
    parser.add_argument('--gcc-lto', action='store_true',
                        help='Optimize the GCC core together before conversion to Amiga Hunk')
    parser.add_argument('--ndk-include', type=Path, help='AmigaOS 3.x NDK INCLUDE_H directory')
    parser.add_argument('--sdk-include', type=Path, help='Preinstalled CGX headers; otherwise download the pinned SDK')
    parser.add_argument('--host-cc', default='clang', help='Host C compiler for atmosphere table generation')
    if not aga:
        parser.add_argument('--cpu', choices=('68020', '68040', '68060'), default=cpu,
                            help='RTG CPU target; 040/060 select 30 Hz with a 60 Hz RTG screen mode')
        parser.add_argument('--benchmark', action='store_true',
                            help='Also build the deterministic indexed-renderer benchmark')
    parser.add_argument('--adf', type=Path, default=ROOT / 'local/media/fa18.adf')
    parser.add_argument('--jobs', type=int, default=8)
    parser.add_argument('--rebuild', action='store_true')
    parser.add_argument('--output', type=Path, help='Output directory; defaults to build/amiga-rtg')
    parser.add_argument('--object-dir', type=Path, help='Separate in-repository object cache for an isolated build')
    parser.add_argument('--winuae-config', type=Path, help='Copy a working Workbench profile for this target and add FA18:')
    parser.add_argument('--winuae-exe', type=Path, help='Create a Windows launcher for the copied profile')
    args = parser.parse_args()
    if not aga:
        cpu = args.cpu
        if cpu in ('68040','68060'):
            label = 'RTG-' + cpu[-3:]
    if args.jobs < 1:
        parser.error('--jobs must be positive')
    if args.gcc_profile and (aga or cpu not in ('68040', '68060')):
        parser.error('--gcc-profile requires RTG --cpu 68040 or 68060')
    if args.gcc_profile and not args.gcc_root:
        parser.error('--gcc-profile requires --gcc-root')
    if args.gcc_lto and not args.gcc_root:
        parser.error('--gcc-lto requires --gcc-root')
    if args.winuae_exe and not args.winuae_config:
        parser.error('--winuae-exe requires --winuae-config')
    vc_path = shutil.which('vc')
    vbcc = args.vbcc_root or (Path(os.environ['VBCC']) if os.environ.get('VBCC') else Path(vc_path).resolve().parents[1] if vc_path else None)
    if not vbcc:
        raise SystemExit('Set VBCC or use --vbcc-root to select a vbcc installation')
    vbcc = vbcc.resolve()
    vc = vbcc / 'bin' / ('vc.exe' if os.name == 'nt' else 'vc')
    ndk = args.ndk_include or vbcc / 'NDK_3.5/Include/INCLUDE_H'
    if not vc.is_file() or not (ndk / 'exec/execbase.h').is_file():
        raise SystemExit('Missing vbcc or NDK: use --vbcc-root and --ndk-include')
    if not args.adf.is_file():
        raise SystemExit(f'Missing game media: {args.adf}; use --adf with your supported disk')
    include = None if aga else args.sdk_include or sdk_headers(ROOT / 'build/amiga-rtg-sdk')
    if include:
        for header in ('cybergraphx/cybergraphics.h', 'clib/cybergraphics_protos.h'):
            if not (include / header).is_file():
                raise SystemExit(f'Missing SDK header: {include / header}')
    obj = (args.object_dir or ROOT / f'build/amiga-{backend}{cpu[-3:] if label in ("RTG-040","RTG-060") else ""}{"-gcc" if args.gcc_root else ""}-obj').resolve()
    if not obj.is_relative_to(ROOT / 'build'):
        parser.error('--object-dir must be inside this repository\'s build directory')
    output = (args.output or ROOT / 'build/amiga-rtg').resolve()
    obj.mkdir(parents=True, exist_ok=True)
    output.mkdir(parents=True, exist_ok=True)
    (output / 'saves').mkdir(exist_ok=True)
    env = dict(os.environ, VBCC=str(vbcc))
    env['PATH'] = str(vbcc / 'bin') + os.pathsep + env.get('PATH', '')
    generator = obj / ('gen_atmosphere.exe' if os.name == 'nt' else 'gen_atmosphere')
    host_flags = ['-std=c11', '-O2', '-D_CRT_SECURE_NO_WARNINGS', '-I', str(ROOT / 'src')]
    if os.name == 'nt':
        host_flags += ['-fuse-ld=lld']
    else:
        host_flags += ['-lm']
    subprocess.run([args.host_cc, str(ROOT / 'tools/native/gen_atmosphere.c'), *host_flags, '-o', str(generator)], check=True)
    assets = obj / 'atmosphere_assets.c'
    subprocess.run([str(generator), str(assets)], check=True)
    integer_assets = obj / 'integer_tables.c'
    subprocess.run([sys.executable, str(ROOT / 'scripts/gen_integer_tables.py'), str(integer_assets)], check=True)
    # Hardware uses live indexed pages and Paula. Desktop-only presentation,
    # PCM/replay diagnostics and expanded-view compositors are not linked.
    sources = hardware_core_sources() + [ROOT / 'src' / name for name in (
        'platform/file_io_amiga.c', 'platform/amiga_aga.c' if aga else 'platform/amiga_rtg.c',
        'platform/amiga_common.c', 'platform/amiga_audio.c', 'platform/amiga_memory.c',
        'platform/amiga_main.c', 'render/atmosphere.c', 'platform/aga_video.c')] + [assets, integer_assets]
    # vbcc -O3 enables interprocedural optimizations; -speed favours execution
    # time. Inline the small access wrappers, but keep large routines and loops
    # compact for the accelerator's instruction cache.
    # Packed scalar views alias the byte-backed game banks. Keep vbcc's
    # pointer/flow optimizations, but disable its type-based alias assumptions.
    optimization = ['-O3', '-speed', '-no-alias-opt', '-inline-depth=3',
                    '-inline-size=8', '-unroll-size=0']
    flags = ['+aos68k', '-c99', *optimization, '-cpu=' + cpu, '-DFA18_NATIVE', '-DFA18_AMIGA', '-DFA18_COMPACT_VIDEO',
             '-DFA18_AMIGA_PACKED_STORAGE',
             '-I' + str(ROOT / 'src'), '-I' + str(vbcc / 'targets/m68k-amigaos/include'),
             '-I' + str(ndk.resolve())]
    if include:
        flags += ['-I' + str(include.resolve())]
    if aga:
        flags += ['-D' + spec['define']]
    elif cpu == '68040':
        flags += ['-DFA18_AMIGA_RTG040']
    elif cpu == '68060':
        flags += ['-DFA18_AMIGA_RTG060']
    gcc = None
    gcc_layout = None
    if args.gcc_root:
        from amiga_gcc import GccCoreCompiler, VBCC_BOUNDARIES
        gcc_sources = [source for source in hardware_core_sources()
                       if source.relative_to(ROOT / 'src').as_posix() not in VBCC_BOUNDARIES]
        gcc_sources.append(ROOT / 'src/render/atmosphere.c')
        gcc = GccCoreCompiler(args.gcc_root, vbcc, ROOT, gcc_sources,
                              profile=args.gcc_profile, lto=args.gcc_lto, cpu=cpu,
                              platform_define=spec['define'] if aga else ('FA18_AMIGA_RTG'+cpu[-3:] if cpu!='68020' else None))
        gcc_layout = gcc.verify_layout(obj, vc, flags, env)
    settings = hashlib.sha256(json.dumps(flags).encode())
    if gcc:
        settings.update(json.dumps(gcc.identity(), sort_keys=True).encode())
    settings.update(b'isolated-vbcc-temporary-directory-v1')
    settings.update(vc.read_bytes())
    for directory in (ROOT / 'src', ndk, *([include] if include else [])):
        for header in sorted(directory.rglob('*.h')):
            settings.update(header.read_bytes())
    common_digest = settings.digest()
    optimization_overrides = {}
    if not gcc:
        optimization_overrides[ROOT / 'src/data/game_data.c'] = (
            '-O1', 'static data only, vbcc IPA workaround')
    if args.platform_check and not gcc:
        optimization_overrides[ROOT / 'tools/native/native_region_dispatch_test.c'] = (
            '-O1', 'test fixture only, vbcc optimizer workaround')

    def compile_source(source):
        relative = source.relative_to(ROOT / 'src') if source.is_relative_to(ROOT / 'src') else (
            source.relative_to(ROOT) if source.is_relative_to(ROOT / 'tools') else Path('generated') / source.name)
        target = obj / relative.with_suffix('.o')
        if gcc and gcc.uses(source):
            target = gcc.output_path(source, target)
        wrapper = obj / 'wrappers' / relative
        stamp = target.with_suffix('.sha256')
        unit_flags = list(flags)
        # Limit vbcc optimizer workarounds to the affected initializer/test
        # units. The linked game routines retain their normal optimization.
        if source in optimization_overrides:
            unit_flags[unit_flags.index('-O3')] = optimization_overrides[source][0]
        digest = hashlib.sha256(common_digest + json.dumps(unit_flags).encode() + source.read_bytes()).hexdigest()
        if not args.rebuild and target.is_file() and stamp.is_file() and stamp.read_text() == digest:
            return target, ''
        target.parent.mkdir(parents=True, exist_ok=True)
        wrapper.parent.mkdir(parents=True, exist_ok=True)
        # vbcc lacks GCC's forced-include option. Generated wrappers apply the
        # same runtime allocation guard as the desktop CMake target.
        wrapper.write_text(f'#include "{(ROOT / "src/platform/runtime_memory.h").as_posix()}"\n#include "{source.as_posix()}"\n')
        command = [str(vc), *unit_flags, '-c', str(wrapper.relative_to(ROOT)), '-o=' + str(target.relative_to(ROOT))]
        # The Windows vc driver reuses one assembler filename. Each compiler
        # needs its own TEMP/TMP directory when building in parallel.
        temporary = obj / 'temp' / relative.with_suffix('')
        temporary.mkdir(parents=True, exist_ok=True)
        compile_env = dict(env, TEMP=str(temporary), TMP=str(temporary))
        if gcc and gcc.uses(source):
            diagnostics = gcc.compile(wrapper, target, compile_env, source=source)
            stamp.write_text(digest)
            return target, diagnostics
        result = subprocess.run(command, cwd=ROOT, env=compile_env, capture_output=True, text=True)
        if result.returncode or not target.is_file() or re.search(r'\b\d+ errors? found!|\berror \d+:', result.stdout + result.stderr):
            raise RuntimeError(f'{relative}\n{result.stdout}{result.stderr}')
        stamp.write_text(digest)
        return target, result.stdout + result.stderr

    results = {}
    with ThreadPoolExecutor(max_workers=args.jobs) as pool:
        tasks = {pool.submit(compile_source, source): source for source in sources}
        failures = []
        for completed, future in enumerate(as_completed(tasks), 1):
            try:
                target, diagnostics = future.result()
                results[tasks[future]] = (target, diagnostics)
            except Exception as error:
                failures.append(str(error))
            if completed % 40 == 0 or completed == len(tasks):
                print(f'Compiled/checked {completed}/{len(tasks)} sources', flush=True)
    (obj / 'compile.log').write_text('\n'.join(v[1] for v in results.values()) + '\n' + '\n'.join(failures))
    if failures:
        raise SystemExit('\n'.join(failures))
    executable_name = f'FA18-{label}-{AMIGA_RTG_VERSION}'
    executable = output / executable_name
    assembly_objects = []
    if aga:
        assembler = vbcc / 'bin' / ('vasmm68k_mot.exe' if os.name == 'nt' else 'vasmm68k_mot')
        for name in assembly_names(backend):
            source = ROOT / 'src/platform/kalms_c2p' / (name + '.s')
            assembled = obj / (name + '.o')
            subprocess.run([str(assembler), '-Fhunk', '-m' + cpu, '-DBPLX=320', '-DBPLY=200',
                            '-DBPLSIZE=8000', '-o', str(assembled), str(source)], check=True, env=env)
            assembly_objects.append(str(assembled.relative_to(ROOT)))
    fast_config = linker_config(vbcc, obj / 'fast-link.config')
    link_sources = sources
    if gcc:
        # Keep the measured GCC layout: entry first, then stable object order.
        # 040 instruction-cache placement affects these large renderer units.
        entry_source = ROOT / 'src/platform/amiga_main.c'
        link_sources = [entry_source] + sorted((s for s in sources if s != entry_source),
                                               key=lambda s: results[s][0])
    link_objects = [results[source][0] for source in link_sources]
    if gcc and gcc.lto:
        combined = obj / 'gcc-lto.o'
        temporary = obj / 'temp/lto'
        temporary.mkdir(parents=True, exist_ok=True)
        diagnostics = gcc.combine([results[s][0] for s in gcc.source_order], combined,
                                  dict(env, TEMP=str(temporary), TMP=str(temporary)))
        if diagnostics:
            (obj / 'lto-link.log').write_text(diagnostics)
        link_objects = [results[s][0] for s in link_sources if s not in gcc.sources] + [combined]
    math_audit = audit_math(link_objects + [ROOT / path for path in assembly_objects])
    link = [str(vc), fast_config, '-cpu=' + cpu,
            *(str(path.relative_to(ROOT)) for path in link_objects),
            *assembly_objects, '-lamiga', '-o=' + str(executable)]
    linked = subprocess.run(link, cwd=ROOT, env=env, capture_output=True, text=True)
    (obj / 'link.log').write_text(linked.stdout + linked.stderr)
    if linked.returncode or not executable.is_file() or 'error ' in linked.stderr:
        raise SystemExit(linked.stdout + linked.stderr)
    if executable.read_bytes()[:4] != bytes.fromhex('000003f3'):
        raise SystemExit('Amiga output is not an Amiga Hunk executable')
    demo_check = None
    if args.demo_check:
        demo_object, diagnostics = compile_source(ROOT / 'tools/native/native_amiga_demo_test.c')
        (obj / 'demo-compile.log').write_text(diagnostics)
        audit_math([demo_object])
        demo_check = output / f'FA18-{label}-DemoCheck-{AMIGA_RTG_VERSION}'
        entry = str(results[ROOT / 'src/platform/amiga_main.c'][0].relative_to(ROOT))
        demo_link = [str(demo_object.relative_to(ROOT)) if arg == entry else arg for arg in link[:-1]]
        tested = subprocess.run(demo_link + ['-o=' + str(demo_check)],
                                cwd=ROOT, env=env, capture_output=True, text=True)
        (obj / 'demo-link.log').write_text(tested.stdout + tested.stderr)
        if tested.returncode or not demo_check.is_file() or demo_check.read_bytes()[:4] != bytes.fromhex('000003f3'):
            raise SystemExit('Cannot link Amiga demo check:\n' + tested.stdout + tested.stderr)
    benchmark = None
    if not aga and args.benchmark:
        benchmark_object, diagnostics = compile_source(ROOT / 'tools/native/native_rtg_benchmark.c')
        (obj / 'benchmark-compile.log').write_text(diagnostics)
        benchmark_audit = audit_math([benchmark_object])
        benchmark = output / f'FA18-{label}-Bench-{AMIGA_RTG_VERSION}'
        entry = str(results[ROOT / 'src/platform/amiga_main.c'][0].relative_to(ROOT))
        benchmark_link = [str(benchmark_object.relative_to(ROOT)) if arg == entry else arg for arg in link[:-1]]
        tested = subprocess.run(benchmark_link + ['-o=' + str(benchmark)],
                                cwd=ROOT, env=env, capture_output=True, text=True)
        (obj / 'benchmark-link.log').write_text(tested.stdout + tested.stderr)
        if tested.returncode or not benchmark.is_file() or benchmark.read_bytes()[:4] != bytes.fromhex('000003f3'):
            raise SystemExit('Cannot link Amiga renderer benchmark:\n' + tested.stdout + tested.stderr)
    display_benchmark = None
    if args.display_benchmark:
        display_object, diagnostics = compile_source(ROOT / 'tools/native/native_amiga_layers.c')
        (obj / 'display-benchmark-compile.log').write_text(diagnostics)
        display_audit = audit_math([display_object])
        display_benchmark = output / f'FA18-{label}-DisplayLayers-{AMIGA_RTG_VERSION}'
        entry = str(results[ROOT / 'src/platform/amiga_main.c'][0].relative_to(ROOT))
        display_link = [str(display_object.relative_to(ROOT)) if arg == entry else arg for arg in link[:-1]]
        tested = subprocess.run(display_link + ['-o=' + str(display_benchmark)],
                                cwd=ROOT, env=env, capture_output=True, text=True)
        (obj / 'display-benchmark-link.log').write_text(tested.stdout + tested.stderr)
        if tested.returncode or not display_benchmark.is_file() or display_benchmark.read_bytes()[:4] != bytes.fromhex('000003f3'):
            raise SystemExit('Cannot link Amiga display benchmark:\n' + tested.stdout + tested.stderr)
    division_check = None
    memory_check = None
    storage_check = None
    if args.arithmetic_check:
        division_object, diagnostics = compile_source(ROOT / 'tools/native/native_division_test.c')
        (obj / 'division-compile.log').write_text(diagnostics)
        division_audit = audit_math([division_object])
        division_check = output / f'FA18-{label}-DivisionCheck-{AMIGA_RTG_VERSION}'
        checked = subprocess.run([str(vc), fast_config, '-cpu=' + cpu,
                                  str(division_object), str(results[integer_assets][0]),
                                  '-lamiga', '-o=' + str(division_check)],
                                 cwd=ROOT, env=env, capture_output=True, text=True)
        (obj / 'division-link.log').write_text(checked.stdout + checked.stderr)
        if checked.returncode or not division_check.is_file() or division_check.read_bytes()[:4] != bytes.fromhex('000003f3'):
            raise SystemExit('Cannot link Amiga division check:\n' + checked.stdout + checked.stderr)
        memory_object, diagnostics = compile_source(ROOT / 'tools/native/native_amiga_memory_test.c')
        (obj / 'memory-compile.log').write_text(diagnostics)
        memory_runtime = results[ROOT / 'src/platform/amiga_memory.c'][0]
        allocation_runtime = results[ROOT / 'src/platform/runtime_memory.c'][0]
        memory_audit = audit_math([memory_object, memory_runtime, allocation_runtime])
        memory_check = output / f'FA18-{label}-MemoryCheck-{AMIGA_RTG_VERSION}'
        checked = subprocess.run([str(vc), fast_config, '-cpu=' + cpu,
                                  str(memory_object), str(memory_runtime), str(allocation_runtime),
                                  '-lamiga', '-o=' + str(memory_check)],
                                 cwd=ROOT, env=env, capture_output=True, text=True)
        (obj / 'memory-link.log').write_text(checked.stdout + checked.stderr)
        if checked.returncode or not memory_check.is_file() or memory_check.read_bytes()[:4] != bytes.fromhex('000003f3'):
            raise SystemExit('Cannot link Amiga memory check:\n' + checked.stdout + checked.stderr)
        if gcc:
            storage_object, diagnostics = compile_source(ROOT / 'tools/native/native_storage_test.c')
            (obj / 'storage-compile.log').write_text(diagnostics)
            storage_audit = audit_math([storage_object])
            storage_check = output / f'FA18-{label}-StorageCheck-{AMIGA_RTG_VERSION}'
            entry = str(results[ROOT / 'src/platform/amiga_main.c'][0].relative_to(ROOT))
            storage_link = [str(storage_object.relative_to(ROOT)) if arg == entry else arg for arg in link[:-1]]
            checked = subprocess.run(storage_link + ['-o=' + str(storage_check)],
                                     cwd=ROOT, env=env, capture_output=True, text=True)
            (obj / 'storage-link.log').write_text(checked.stdout + checked.stderr)
            if checked.returncode or not storage_check.is_file():
                raise SystemExit('Cannot link GCC storage check:\n' + checked.stdout + checked.stderr)
    platform_checks = {}
    platform_audits = {}
    if args.platform_check:
        for name, source in (('Clock', 'native_amiga_clock_test.c'),
                             ('Sort', 'native_amiga_sort_test.c'),
                             ('Region', 'native_region_dispatch_test.c'),
                             ('Voice', 'native_voice_program_test.c'),
                             ('Route', 'native_mission_callbacks_test.c'),
                             ('Video', 'native_amiga_aga_test.c' if aga else 'native_amiga_rtg_display_test.c')):
            check_object, diagnostics = compile_source(ROOT / 'tools/native' / source)
            (obj / f'{name.lower()}-compile.log').write_text(diagnostics)
            platform_audits[name] = audit_math([check_object])
            binary = output / f'FA18-{label}-{name}Check-{AMIGA_RTG_VERSION}'
            entry = str(results[ROOT / 'src/platform/amiga_main.c'][0].relative_to(ROOT))
            check_link = [str(check_object.relative_to(ROOT)) if arg == entry else arg for arg in link[:-1]]
            tested = subprocess.run(check_link + ['-o=' + str(binary)],
                                    cwd=ROOT, env=env, capture_output=True, text=True)
            (obj / f'{name.lower()}-link.log').write_text(tested.stdout + tested.stderr)
            if tested.returncode or not binary.is_file() or binary.read_bytes()[:4] != bytes.fromhex('000003f3'):
                raise SystemExit(f'Cannot link Amiga {name} check:\n' + tested.stdout + tested.stderr)
            platform_checks[name] = binary
    memory_layout = {path.name: audit_fast_ram(path) for path in
                     (executable, demo_check, benchmark, display_benchmark, division_check, memory_check, storage_check,
                      *platform_checks.values())
                     if path is not None}
    shutil.copy2(args.adf, output / 'fa18.adf')
    suffix = label.replace('-', '')
    launchers = (('StartFA18', ''), ('StartDemo', ' --demo')) if label == 'RTG' else (
        (f'Start{suffix}', ''), (f'StartDemo{suffix}', ' --demo'))
    for name, extra in launchers:
        (output / name).write_text('Stack 262144\nFA18:' + executable_name + ' --adf FA18:fa18.adf --save-dir FA18:saves' + extra + '\n', encoding='ascii', newline='\n')
    shutil.copy2(ROOT / 'README-AMIGA.md', output / 'ReadMe')
    shutil.copy2(ROOT / 'src/platform/kalms_c2p/upstream-readme.txt', output / 'Kalms-C2P-ReadMe.txt')
    report = {'version': AMIGA_RTG_VERSION, 'target': f'm68k-amigaos-{cpu}-softfloat-{backend}',
              'compiler_flags': flags,
              'compiler_overrides': {source.relative_to(ROOT).as_posix(): '; '.join(value)
                                     for source, value in optimization_overrides.items()},
              'executable_sha256': hashlib.sha256(executable.read_bytes()).hexdigest(),
              'adf_sha256': hashlib.sha256((output / 'fa18.adf').read_bytes()).hexdigest(),
              'sources': len(sources), 'cpu_or_chipset_emulation': False,
              'link_order': [source.relative_to(ROOT).as_posix() for source in link_sources],
              'link_objects': [path.relative_to(ROOT).as_posix() for path in link_objects],
              'fast_ram': memory_layout,
              'arithmetic': {**math_audit, 'simulation_scale_table_bytes': 24576,
                             'reciprocal_table_bytes': 262144,
                             'reciprocal_table_memory': 'constant CPU data; no Chip allocation',
                             'simulation_scale_runtime_divisions': 0,
                             'ground_fog_divisions_per_altitude_change': 6},
              'video': {'width': 320, 'height': 200, 'depth': 8, 'palette_entries': 256,
                        'fog': 'graphics-menu', 'compact_canvas': True, 'scaling': not aga, 'extended_view': False,
                        'direct_indexed': True, 'screen_bitplanes': aga, 'framebuffer_conversion': True,
                        'rtg_output_depths': [] if aga else [8, 15, 16, 24, 32],
                        'rtg_integer_scale': not aga,
                        'fog_applied': 'rasterization', 'world_draws_per_image': 1,
                        'presentation_hz': {'pal':50,'ntsc':60} if aga else 60,
                        'service_hz': {'pal':50,'ntsc':60} if aga else 60,
                        'rtg_display_hz_options': [] if aga else [50, 60],
                        'simulation_hz': {'pal':50,'ntsc':60} if aga else 60,
                        'pal_services_hz': 50, 'audio_timing_hz': 50,
                        'audio_service': 'wall-clock with cooperative raster checkpoints', 'interpolation': False,
                        'snapshot_bytes': 0, 'indexed_page_owners': 1},
              'sdk_archives': [{'name': a, 'url': b, 'sha256': c} for a, b, c in (SDK_ARCHIVES if include else ())]}
    if demo_check:
        report['demo_check'] = {'executable': demo_check.name,
                                'sha256': hashlib.sha256(demo_check.read_bytes()).hexdigest()}
    if platform_checks:
        report['platform_checks'] = {name: {'executable': binary.name,
                                          'sha256': hashlib.sha256(binary.read_bytes()).hexdigest(),
                                          'arithmetic': platform_audits[name]}
                                     for name, binary in platform_checks.items()}
    if gcc:
        report['gcc_core'] = {**gcc.identity(), 'layout': gcc_layout,
                              'sources': sum(gcc.uses(source) for source in sources),
                              'object_format': ('ELF IR lowered to combined Amiga Hunk before arithmetic audit'
                                                if gcc.lto else 'ELF converted to Amiga Hunk before arithmetic audit')}
    if storage_check:
        report['storage_check'] = {'executable': storage_check.name,
                                   'sha256': hashlib.sha256(storage_check.read_bytes()).hexdigest(),
                                   'arithmetic': storage_audit}
    if aga:
        report['video'].update(display_chip_bytes=128000, double_buffered=True,
                               c2p_original16='c2p1x1_4_c5_gen', c2p_original=spec['c2p'],
                               c2p_selection='four planes only when every base pixel is below 16',
                               c2p_fog='c2p1x1_8_c5_040',
                               c2p_revision='d8ecf79a3325615305dd800ae7704b518e0d9dda')
    if benchmark:
        report['benchmark'] = {'executable': benchmark.name,
                               'sha256': hashlib.sha256(benchmark.read_bytes()).hexdigest(),
                               'arithmetic': benchmark_audit}
    if division_check:
        report['division_check'] = {'executable': division_check.name,
                                    'sha256': hashlib.sha256(division_check.read_bytes()).hexdigest(),
                                    'arithmetic': division_audit}
    if memory_check:
        report['memory_check'] = {'executable': memory_check.name,
                                 'sha256': hashlib.sha256(memory_check.read_bytes()).hexdigest(),
                                 'arithmetic': memory_audit}
    if display_benchmark:
        report['display_benchmark'] = {'executable': display_benchmark.name,
                                       'sha256': hashlib.sha256(display_benchmark.read_bytes()).hexdigest(),
                                       'arithmetic': display_audit}
    if args.winuae_config:
        report['winuae'] = winuae_config(args.winuae_config, args.winuae_exe, output, backend)
    (obj / 'build-report.json').write_text(json.dumps(report, indent=2) + '\n')
    print(f'WinUAE directory: {output}\nExecutable: {executable}')


if __name__ == '__main__':
    main()
