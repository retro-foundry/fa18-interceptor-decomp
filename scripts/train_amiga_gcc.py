"""Build/export checked RTG target arc training; never publish the trainer."""
from __future__ import annotations

import argparse
from concurrent.futures import ThreadPoolExecutor
import gzip
import hashlib
import json
import os
from pathlib import Path
import re
import struct
import subprocess

from amiga_fast_ram import audit as audit_fast, linker_config
from amiga_gcc import GccCoreCompiler, VBCC_BOUNDARIES
from amiga_gcc_profile import TRAINING_FLAGS, assembly_metadata, semantic_flags, source_hash
from amiga_math_audit import audit as audit_math
from build_amiga import hardware_core_sources

ROOT = Path(__file__).resolve().parents[1]


def run(command, log, env):
    result = subprocess.run(command, cwd=ROOT, env=env, capture_output=True, text=True)
    log.write_text(result.stdout + result.stderr)
    if result.returncode:
        raise RuntimeError(f'Training build failed; see {log}\n{result.stdout}{result.stderr}')


def export_source(units, identifier):
    declarations, records = [], []
    for unit in units:
        for index, fn in enumerate(unit['metadata']['functions']):
            if not fn['count']:
                continue
            symbol = f'fa18_profile_{unit["index"]}_{index}'
            declarations.append(f'extern const uint32_t {symbol}[];')
            records.append(f'{{{unit["index"]},{index},{2*fn["count"]},{symbol}}}')
    header = ','.join(str(n) + 'u' for n in (0x46504732, len(records), *struct.unpack('>8I', bytes.fromhex(identifier))))
    return '''#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include "math/integer.h"
''' + '\n'.join(declarations) + '''
static const struct {uint32_t unit,function,words;const uint32_t *values;} records[]={
''' + ',\n'.join(records) + '''};
/* Freestanding collection never merges. An unexpected merge must fail. */
void __gcov_merge_add(void){fputs("Unexpected profile merge invocation\\n",stderr);abort();}
/* GCC can strength-reduce the instrumented 64-bit arc counters into a
 * product. The trainer alone supplies that helper using 32-bit word products. */
uint64_t __muldi3(uint64_t a,uint64_t b){return native_mulu64_words(a,b);}
void fa18_profile_dump(const char *path){
 FILE *f=fopen(path,"wb");if(!f){perror("profile export");abort();}
 const uint32_t header[]={''' + header + '''};
 if(fwrite(header,sizeof header,1,f)!=1)abort();
 for(unsigned i=0;i<sizeof records/sizeof records[0];++i){
  const uint32_t h[3]={records[i].unit,records[i].function,records[i].words};
  if(fwrite(h,sizeof h,1,f)!=1 || fwrite(records[i].values,4,records[i].words,f)!=records[i].words)abort();
 }
 if(fclose(f))abort();puts("GCC target arc counters exported");
}
'''


def read_dump(raw, metadata):
    if len(raw) < 40 or len(raw) > 512 * 1024 * 1024:
        raise ValueError('Invalid target profile capture extent')
    magic, records = struct.unpack_from('>II', raw)
    if magic != 0x46504732 or raw[8:40].hex() != metadata['identifier']:
        raise ValueError('Target capture does not belong to this training metadata')
    units = metadata['units']
    expected = {(u['index'], i): fn['count'] for u in units
                for i, fn in enumerate(u['metadata']['functions']) if fn['count']}
    if records != len(expected):
        raise ValueError('Target profile record count mismatch')
    position, counts = 40, {}
    for _ in range(records):
        if position + 12 > len(raw):
            raise ValueError('Truncated target profile record')
        unit, function, words = struct.unpack_from('>III', raw, position)
        position += 12
        key = unit, function
        if key in counts or key not in expected or words != 2 * expected[key]:
            raise ValueError('Target profile function/counter extent mismatch')
        if position + words * 4 > len(raw):
            raise ValueError('Truncated target profile counters')
        values = struct.unpack_from('>' + str(words) + 'I', raw, position)
        position += words * 4
        counts[key] = [(values[k] << 32) | values[k+1] for k in range(0, words, 2)]
    if position != len(raw):
        raise ValueError('Trailing bytes in target profile capture')
    return counts


def equivalent_state_dumps(reference, training, logs):
    """Compare both complete banks, accepting only matching relocated pointers.

    The native typed image and the low buffer bank move between executables.
    Their addresses precede the exact bytes hashed by the target benchmark.
    Every changed byte must belong to a full word addressing the same bank and
    offset on each machine. All remaining bytes must match exactly.
    """
    extent = 0x80000
    states, bases = [], []
    for path, log in zip((reference, training), logs):
        with path.open('rb') as stream:
            data = stream.read(2 * extent + 9)
        if len(data) != 2 * extent + 8 or hashlib.sha256(data[8:]).hexdigest() != log['ram']:
            raise ValueError(f'State dump does not match its benchmark: {path}')
        addresses = struct.unpack_from('>II', data)
        if any(not at or at > 0xffffffff - extent for at in addresses) or abs(addresses[0] - addresses[1]) < extent:
            raise ValueError(f'Invalid native state bank addresses: {path}')
        bases.append(addresses)
        states.append(bytearray(data[8:]))

    def relative(state, addresses, at):
        value = struct.unpack_from('>I', state, at)[0]
        for bank, address in enumerate(addresses):
            if address <= value < address + extent:
                return bank, value - address
        return None

    a, b = states
    relocated, end = 0, 0
    for index in range(len(a)):
        if index < end or a[index] == b[index]:
            continue
        for start in range(max(end, index - 3), min(index + 1, len(a) - 3)):
            value = relative(a, bases[0], start)
            if value is not None and relative(b, bases[1], start) == value:
                bank, offset = value
                canonical = offset + (0xc00000 if bank else 0)
                struct.pack_into('>I', a, start, canonical)
                struct.pack_into('>I', b, start, canonical)
                relocated += 1
                end = start + 4
                break
        else:
            raise ValueError(f'Training changed non-pointer RAM at snapshot offset {index:#x}')
    if a != b:
        raise ValueError('Training changed complete game RAM')
    return hashlib.sha256(a).hexdigest(), relocated


def build(args):
    output = args.output.resolve()
    if not 1 <= args.pal_ticks <= 15000:
        raise ValueError('Training PAL ticks must be 1..15000')
    workload = {'pal': args.pal_ticks, 'assisted': int(args.assist_demo)}
    if output.exists():
        raise ValueError(f'Training output already exists: {output}; select a fresh directory')
    cache = (args.object_dir or ROOT / f'build/amiga-rtg{args.cpu[-3:]}-gcc-obj').resolve()
    for name in ['build-report.json', 'atmosphere_assets.c', 'integer_tables.c']:
        if not (cache / name).is_file():
            raise ValueError('Build the selected RTG CPU with --gcc-root and --benchmark first; missing ' + str(cache / name))
    if args.jobs < 1:
        raise ValueError('--jobs must be positive')
    report = json.loads((cache / 'build-report.json').read_text())
    vf = report['compiler_flags']
    cpu = args.cpu
    platform = 'FA18_AMIGA_RTG' + cpu[-3:]
    if f'-cpu={cpu}' not in vf or f'-D{platform}' not in vf:
        raise ValueError('Training requires the selected RTG CPU object configuration')
    vbcc = args.vbcc_root.resolve()
    gcc = GccCoreCompiler(args.gcc_root, vbcc, ROOT, [], cpu=cpu, platform_define=platform)
    base_flags = list(gcc.flags)
    if gcc.version != '15.2.0':
        raise ValueError('The checked arc exporter currently requires GCC 15.2.0')
    output.mkdir(parents=True)
    gcc.flags += TRAINING_FLAGS
    env = dict(os.environ, VBCC=str(vbcc))
    env['PATH'] = str(vbcc / 'bin') + os.pathsep + env.get('PATH', '')
    gnu = [p for p in hardware_core_sources() if p.relative_to(ROOT/'src').as_posix() not in VBCC_BOUNDARIES]
    gnu.append(ROOT/'src/render/atmosphere.c')

    def instrument(item):
        index, source = item
        directory = output / source.relative_to(ROOT).with_suffix('')
        directory.mkdir(parents=True)
        local_env = dict(env, TEMP=str(directory), TMP=str(directory))
        wrapper = directory/'wrapper.c'
        wrapper.write_text(f'#include "{(ROOT/"src/platform/runtime_memory.h").as_posix()}"\n#include "{source.as_posix()}"\n')
        target = directory/'code.o'
        (directory/'compile.log').write_text(gcc.compile(wrapper, target, local_env))
        assembly = target.with_suffix('.gcc.s')
        text = assembly.read_text()
        info = assembly_metadata(text)
        if info is None:
            info = {'functions': []}
        for fn_index, fn in enumerate(info['functions']):
            if fn['count']:
                alias = f'_fa18_profile_{index}_{fn_index}'
                text += f'\n.globl {alias}\n.set {alias},{fn["counter_symbol"]}\n'
        assembly.write_text(text)
        run([str(gcc.assembler), '-m'+cpu, str(assembly), '-o', str(target.with_suffix('.elf.o'))], directory/'assemble.log', local_env)
        run([str(gcc.vlink), '-r', '-bamigahunk', str(target.with_suffix('.elf.o')), '-o', str(target)], directory/'convert.log', local_env)
        for suffix in ['.gcc.s', '.elf.o']:
            path = target.with_suffix(suffix)
            raw = path.read_bytes()
            zipped = path.with_name(path.name+'.gz')
            zipped.write_bytes(gzip.compress(raw, mtime=0))
            if gzip.decompress(zipped.read_bytes()) != raw:
                raise ValueError(f'Cannot retain training object: {path}')
            path.unlink()
        return {'index': index, 'source': source.relative_to(ROOT).as_posix(),
                'sha256': source_hash(source), 'metadata': info, 'object': str(target)}

    with ThreadPoolExecutor(max_workers=args.jobs) as pool:
        units = list(pool.map(instrument, enumerate(gnu)))
    headers = {p.relative_to(ROOT).as_posix(): source_hash(p) for p in sorted((ROOT/'src').rglob('*.h'))}
    identifier = hashlib.sha256(json.dumps({'units': units, 'headers': headers, 'flags': base_flags,
                                            'workload': workload}, sort_keys=True).encode()).hexdigest()
    metadata = {'schema': 1, 'identifier': identifier, 'gcc_version': gcc.version,
                'semantic_flags': semantic_flags(base_flags), 'headers': headers, 'units': units,
                'workload': workload}
    (output/'metadata.json').write_text(json.dumps(metadata, indent=2)+'\n')

    suffix = '.exe' if os.name == 'nt' else ''
    # Use the SDK driver with its platform suffix on Windows.
    vc = vbcc/'bin'/('vc'+suffix)
    def compile_vbcc(source, name):
        wrapper = output/(name+'-wrapper.c')
        wrapper.write_text(f'#include "{(ROOT/"src/platform/runtime_memory.h").as_posix()}"\n#include "{source.as_posix()}"\n')
        obj = output/(name+'.o')
        run([str(vc), *vf, '-c', str(wrapper), '-o='+str(obj)], output/(name+'-compile.log'), dict(env, TEMP=str(output), TMP=str(output)))
        return obj
    exporter = output/'export.c'
    exporter.write_text(export_source(units, identifier))
    export_obj = compile_vbcc(exporter, 'export')
    bench = (ROOT/'tools/native/native_rtg_benchmark.c').read_text()
    unlock = '    amiga_runtime_memory_lock(0);native_clock_set_source(NULL,NULL);'
    main = 'int main(int argc,char **argv) {return native_amiga_fast_main(benchmark_main,argc,argv);}'
    if bench.count(unlock) != 1 or bench.count(main) != 1:
        raise ValueError('Benchmark entry changed; review the training hook')
    bench = ('void fa18_profile_dump(const char *);\nstatic const char *fa18_profile_output;\n' + bench.replace(
        unlock, unlock+'\n    if(result==0)fa18_profile_dump(fa18_profile_output);').replace(
        main, 'int main(int argc,char **argv) {if(argc<5 || argc>8){puts("ProfileTrain ADF SAVE-DIR INTERVAL OUTPUT [STATE-DUMP [PAL-TICKS [ASSISTED]]]");return 20;}fa18_profile_output=argv[4];for(int i=4;i<argc-1;++i)argv[i]=argv[i+1];return native_amiga_fast_main(benchmark_main,argc-1,argv);}'))
    entry = output/'entry.c'
    entry.write_text(bench)
    entry_obj = compile_vbcc(entry, 'entry')
    # Rebuild the non-GCC boundaries too; the cache supplies generated asset C,
    # never stale game objects. Training retains the normal compiler partition.
    all_sources = hardware_core_sources() + [ROOT/'src'/name for name in (
        'platform/file_io_amiga.c', 'platform/amiga_rtg.c', 'platform/amiga_common.c',
        'platform/amiga_audio.c', 'platform/amiga_memory.c', 'render/atmosphere.c', 'platform/aga_video.c')]
    all_sources += [cache/'atmosphere_assets.c', cache/'integer_tables.c']
    objects = {ROOT/u['source']: Path(u['object']) for u in units}
    for source in all_sources:
        if source not in objects:
            objects[source] = compile_vbcc(source, 'boundary-'+str(len(objects)))
    config = linker_config(vbcc, output/'fast-link.config')
    program = output/('FA18-RTG-'+cpu[-3:]+'-ProfileTrain')
    local_env = dict(env, TEMP=str(output), TMP=str(output))
    run([str(vc), config, '-cpu='+cpu, str(entry_obj), str(export_obj),
         *(os.path.relpath(objects[p], ROOT) for p in all_sources), '-lamiga', '-o='+str(program)], output/'link.log', local_env)
    identity = {'sha256': hashlib.sha256(program.read_bytes()).hexdigest(),
                'fast_ram': audit_fast(program), 'arithmetic': audit_math([*objects.values(), entry_obj, export_obj]),
                'identifier': identifier, 'scope': 'Instrumented training only; never ship or report its speed as game FPS.'}
    (output/'build-report.json').write_text(json.dumps(identity, indent=2)+'\n')
    print('Training executable:', program)
    print('Run: ProfileTrain ADF SAVE-DIR 1 OUTPUT; retain the normal benchmark reference log.')


def checked_capture(metadata, raw_path, reference_log, training_log,
                    reference_state, training_state, interval):
    workload = metadata.get('workload', {'pal': 1000, 'assisted': 0})
    with raw_path.open('rb') as stream:
        raw = stream.read(512 * 1024 * 1024 + 1)
    counts = read_dump(raw, metadata)
    if not any(any(values) for values in counts.values()):
        raise ValueError('Target arc capture contains no executed counters')
    logs = []
    for path in [reference_log, training_log]:
        lines = [line for line in path.read_text().splitlines() if line.startswith('fog=')]
        if len(lines) != 1:
            raise ValueError(f'Expected one complete benchmark result: {path}')
        values = dict(re.findall(r'(\w+)=([^\s]+)', lines[0]))
        if any(values.get(k) != v for k, v in {'fog': '0', 'interval': str(interval), 'pal': str(workload['pal']), 'violations': '0', 'planes': '0'}.items()) or values.get('assisted', '0') != str(workload['assisted']) or any(int(values.get(k, '0')) <= 0 for k in ('physics', 'worlds')):
            raise ValueError(f'Training/reference workload did not complete correctly: {path}')
        logs.append(values)
    if any(logs[0][k] != logs[1][k] for k in ['physics', 'worlds', 'pixels']):
        raise ValueError('Training changed simulation counts or indexed pages')
    relocated = 0
    if reference_state or training_state:
        if not reference_state or not training_state:
            raise ValueError('Supply both complete state dumps for relocation comparison')
        ram_hash, relocated = equivalent_state_dumps(reference_state, training_state, logs)
    else:
        if logs[0]['ram'] != logs[1]['ram']:
            raise ValueError('Training changed complete game RAM; compare the two native state dumps')
        ram_hash = logs[0]['ram']
    if 'GCC target arc counters exported' not in training_log.read_text():
        raise ValueError('Training log lacks successful counter export')
    identity = {'raw_sha256': hashlib.sha256(raw).hexdigest(),
                'worlds': int(logs[0]['worlds']), 'physics': int(logs[0]['physics']),
                'ram_sha256': ram_hash, 'relocated_words': relocated, 'pages_sha256': logs[0]['pixels']}
    return counts, identity


def import_capture(args):
    metadata = json.loads(args.metadata.read_text())
    workload = metadata.get('workload', {'pal': 1000, 'assisted': 0})
    counts, identity = checked_capture(metadata, args.raw, args.reference_log, args.training_log,
                                        args.reference_state, args.training_state, 1)
    catchup = (args.catchup_raw, args.catchup_reference_log, args.catchup_training_log,
               args.catchup_reference_state, args.catchup_training_state)
    training = {'identifier': metadata['identifier'], 'pal_services': workload['pal'],
                'assisted': workload['assisted'], **identity,
                'scope': 'Complete base demo with full drawing; counter collection only, not FPS.'}
    if any(catchup):
        if not all(catchup):
            raise ValueError('Supply the catch-up counters, both logs and both complete state dumps')
        skipped, skipped_identity = checked_capture(metadata, *catchup, 8)
        if identity['physics'] != skipped_identity['physics']:
            raise ValueError('Catch-up training changed the complete simulation step count')
        if (skipped_identity['worlds'] >= identity['worlds'] or
            identity['raw_sha256'] == skipped_identity['raw_sha256']):
            raise ValueError('Catch-up capture did not record a distinct discarded-raster workload')
        counts = {key: [a+b for a, b in zip(values, skipped[key])] for key, values in counts.items()}
        training['catchup'] = {'draw_interval': 8, **skipped_identity}
        training['scope'] = ('Equal-weight complete demo counter captures with full and interval-eight '
                             'drawing; counter collection only, not FPS.')
    for name, expected in metadata['headers'].items():
        if source_hash(ROOT/name) != expected:
            raise ValueError(f'Source changed since training: {name}')
    units = {}
    for unit in metadata['units']:
        if source_hash(ROOT/unit['source']) != unit['sha256']:
            raise ValueError('Source changed since training: '+unit['source'])
        units[unit['source']] = {'sha256': unit['sha256'], 'functions': {
            fn['name']: {'cfg_checksum': fn['cfg_checksum'], 'counts': counts.get((unit['index'], i), [])}
            for i, fn in enumerate(unit['metadata']['functions'])}}
    data = {'schema': 1, 'source_hash_format': 'C-newlines-LF', 'gcc_version': metadata['gcc_version'],
            'target': 'm68k-amiga-elf', 'semantic_flags': metadata['semantic_flags'],
            'headers': metadata['headers'], 'units': units,
            'training': training}
    args.output.parent.mkdir(parents=True, exist_ok=True)
    args.output.write_bytes(gzip.compress(json.dumps(data, sort_keys=True, separators=(',', ':')).encode(), mtime=0))
    print('Checked portable arc dataset:', args.output)


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    commands = parser.add_subparsers(dest='command', required=True)
    make = commands.add_parser('build')
    make.add_argument('--gcc-root', type=Path, required=True)
    make.add_argument('--vbcc-root', type=Path, required=True)
    make.add_argument('--cpu', choices=('68040', '68060'), default='68040')
    make.add_argument('--object-dir', type=Path)
    make.add_argument('--output', type=Path, default=ROOT/'build/amiga-gcc-profile-training')
    make.add_argument('--jobs', type=int, default=4)
    make.add_argument('--pal-ticks', type=int, default=1000)
    make.add_argument('--assist-demo', action='store_true')
    collect = commands.add_parser('import')
    for option in ['metadata', 'raw', 'reference-log', 'training-log', 'output']:
        collect.add_argument('--'+option, type=Path, required=True)
    collect.add_argument('--reference-state', type=Path)
    collect.add_argument('--training-state', type=Path)
    for option in ['raw', 'reference-log', 'training-log', 'reference-state', 'training-state']:
        collect.add_argument('--catchup-'+option, type=Path)
    args = parser.parse_args()
    (build if args.command == 'build' else import_capture)(args)


if __name__ == '__main__':
    main()
