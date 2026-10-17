"""GCC game-core objects with the existing vbcc AmigaOS/CRT boundary."""
from __future__ import annotations

import hashlib
import os
from pathlib import Path
import re
import subprocess


VBCC_BOUNDARIES = {'platform/runtime_memory.c', 'game/storage.c', 'game/clock.c'}


class GccCoreCompiler:
    def __init__(self, root, vbcc, project, sources, profile=None):
        self.root = root.resolve()
        self.project = project
        suffix = '.exe' if os.name == 'nt' else ''
        self.gcc = self.root / 'bin' / ('m68k-amiga-elf-gcc' + suffix)
        self.assembler = self.root / 'bin' / ('m68k-amiga-elf-as' + suffix)
        self.vlink = vbcc / 'bin' / ('vlink' + suffix)
        if not self.gcc.is_file() or not self.assembler.is_file():
            raise SystemExit('--gcc-root must contain bin/m68k-amiga-elf-gcc and bin/m68k-amiga-elf-as')
        self.version = subprocess.check_output([str(self.gcc), '-dumpfullversion'], text=True).strip()
        target = subprocess.check_output([str(self.gcc), '-dumpmachine'], text=True).strip()
        if target != 'm68k-amiga-elf' or not re.fullmatch(r'[\d.]+', self.version):
            raise SystemExit(f'Expected m68k-amiga-elf GCC, found {target} {self.version}')
        libexec = self.root / 'libexec/gcc/m68k-amiga-elf' / self.version
        self.cc1 = libexec / ('cc1' + suffix)
        if not self.cc1.is_file():
            raise SystemExit(f'Missing GCC C compiler: {self.cc1}')
        self.sources = set(sources)
        self.flags = [
            '-B' + str(libexec) + '/', '-std=c11', '-O3', '-m68040', '-msoft-float',
            '-fleading-underscore', '-freg-struct-return', '-fno-strict-aliasing', '-fwrapv',
            '-mno-strict-align', '-fno-asynchronous-unwind-tables', '-fno-unwind-tables', '-fno-ident',
            '-DFA18_NATIVE', '-DFA18_AMIGA', '-DFA18_COMPACT_VIDEO', '-DFA18_AMIGA_PACKED_STORAGE',
            '-DFA18_AMIGA_RTG040', '-D__NOINLINE__', '-D__offsetof=__builtin_offsetof',
            '-I' + str(self.root / 'lib/gcc/m68k-amiga-elf' / self.version / 'include'),
            '-I' + str(vbcc / 'targets/m68k-amigaos/include'), '-I' + str(project / 'src'),
        ]
        # The legacy CRT declares these with its own va_list. The core has no
        # v* calls; its scalar CRT calls retain the existing stack ABI.
        self.flags += ['-fno-builtin-' + name for name in (
            'vprintf', 'vfprintf', 'vsprintf', 'vsnprintf', 'vscanf', 'vfscanf', 'vsscanf')]
        self.profile = None
        if profile is not None:
            from amiga_gcc_profile import GccArcProfile
            self.profile = GccArcProfile(profile, project, self.version, self.flags)

    def uses(self, source):
        return source in self.sources or (source.parent == self.project / 'tools/native' and
            source.name in {'native_division_test.c', 'native_storage_test.c', 'native_clip_stage_test.c'})

    def identity(self):
        return {'version': self.version, 'target': 'm68k-amiga-elf', 'flags': self.flags,
                'core_sources': sorted(p.relative_to(self.project).as_posix() for p in self.sources),
                'driver_sha256': hashlib.sha256(Path(__file__).read_bytes()).hexdigest(),
                'tools': {str(p): hashlib.sha256(p.read_bytes()).hexdigest()
                          for p in (self.gcc, self.cc1, self.assembler, self.vlink)},
                'profile': self.profile.identity() if self.profile else None}

    def compile(self, wrapper, target, env, source=None):
        assembly = target.with_suffix('.gcc.s')
        elf = target.with_suffix('.elf.o')
        flags = self.flags
        diagnostics = []
        if self.profile:
            if source is None:
                raise ValueError('Profiled GCC compilation requires its original source path')
            if source in self.sources:
                from amiga_gcc_profile import PROFILE_FLAGS, TRAINING_FLAGS
                command = [str(self.gcc), *flags, *TRAINING_FLAGS, '-S', str(wrapper), '-o', str(assembly)]
                result = subprocess.run(command, cwd=self.project, env=env, capture_output=True, text=True)
                diagnostics += [result.stdout, result.stderr]
                if result.returncode:
                    raise RuntimeError('GCC profile metadata generation failed:\n' + ''.join(diagnostics))
                self.profile.materialize(source, assembly, target.with_suffix('.gcc.gcda'))
                flags = [*flags, *PROFILE_FLAGS]
        commands = [
            [str(self.gcc), *flags, '-S', str(wrapper), '-o', str(assembly)],
            [str(self.assembler), '-m68040', str(assembly), '-o', str(elf)],
            [str(self.vlink), '-r', '-bamigahunk', str(elf), '-o', str(target)],
        ]
        for command in commands:
            result = subprocess.run(command, cwd=self.project, env=env, capture_output=True, text=True)
            diagnostics += [result.stdout, result.stderr]
            if result.returncode:
                raise RuntimeError('GCC core compilation failed:\n' + ''.join(diagnostics))
        return ''.join(diagnostics)

    def verify_layout(self, directory, vc, vbcc_flags, env):
        source = directory / 'compiler-abi.c'
        source.write_text('''#include "game/frontend.h"
#include "render/chunky.h"
#include "render/widescreen.h"
#include <stddef.h>
const unsigned abi_layout_values[]={sizeof(NativeFrontend),sizeof(NativeChunky),sizeof(NativeWidescreen),
offsetof(NativeChunky,storage),offsetof(NativeChunky,revision),offsetof(NativeChunky,semantic_only),
offsetof(NativeWidescreen,scratch),offsetof(NativeWidescreen,atmosphere),offsetof(NativeWidescreen,target_indices),
offsetof(NativeFrontend,audio),offsetof(NativeFrontend,simulation_time),offsetof(NativeFrontend,ticks)};
''')
        outputs = {}
        for compiler, command in [
            ('gcc', [str(self.gcc), *self.flags, '-S', str(source), '-o']),
            ('vbcc', [str(vc), *vbcc_flags, '-S', str(source), '-o=']),
        ]:
            assembly = directory / ('compiler-abi-' + compiler + '.s')
            if compiler == 'gcc':
                command += [str(assembly)]
            else:
                command[-1] += str(assembly)
            result = subprocess.run(command, cwd=self.project, env=env, capture_output=True, text=True)
            (directory / ('compiler-abi-' + compiler + '.log')).write_text(result.stdout + result.stderr)
            if result.returncode:
                raise RuntimeError(f'{compiler} ABI probe failed:\n' + result.stdout + result.stderr)
            text = assembly.read_text().split('_abi_layout_values', 1)[1]
            pattern = r'^\s*\.long\s+([0-9]+)' if compiler == 'gcc' else r'^\s*dc\.l\s+([$0-9a-fA-F]+)'
            outputs[compiler] = [int(x.replace('$', '0x'), 0) for x in re.findall(pattern, text, re.M)]
        if len(outputs['gcc']) != 12 or outputs['gcc'] != outputs['vbcc']:
            raise RuntimeError(f'GCC/vbcc native layout mismatch: {outputs}')
        return outputs
