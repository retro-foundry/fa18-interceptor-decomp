"""GCC game-core objects with the existing vbcc AmigaOS/CRT boundary."""
from __future__ import annotations

import hashlib
import json
import os
from pathlib import Path
import re
import subprocess


VBCC_BOUNDARIES = {'platform/runtime_memory.c', 'game/storage.c', 'game/clock.c'}
LTO_FLAGS = ['-flto=4', '-flto-partition=one', '-fno-use-linker-plugin',
             '-Werror=lto-type-mismatch']


class GccCoreCompiler:
    def __init__(self, root, vbcc, project, sources, profile=None, lto=False,
                 cpu='68040', platform_define='FA18_AMIGA_RTG040'):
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
        self.source_order = list(sources)
        self.sources = set(self.source_order)
        self.lto = lto
        self.cpu = cpu
        self.compiler_tools = [self.gcc, self.cc1, self.assembler, self.vlink]
        if lto:
            self.compiler_tools += [libexec / (name + suffix) for name in
                                    ('lto1', 'lto-wrapper', 'collect2')]
            for tool in self.compiler_tools:
                if not tool.is_file():
                    raise SystemExit(f'Missing GCC LTO tool: {tool}')
        self.flags = [
            '-B' + str(libexec) + '/', '-std=c11', '-O3', '-m' + cpu, '-msoft-float',
            '-fleading-underscore', '-freg-struct-return', '-fno-strict-aliasing', '-fwrapv',
            # GCC 15.2's m68k auto-inc pass can emit MOVE.B (a0)+,(a0,d0),
            # shifting byte copies by one. Keep independent effective addresses.
            '-fno-auto-inc-dec',
            '-mno-strict-align', '-fno-asynchronous-unwind-tables', '-fno-unwind-tables', '-fno-ident',
            '-DFA18_NATIVE', '-DFA18_AMIGA', '-DFA18_COMPACT_VIDEO', '-DFA18_AMIGA_PACKED_STORAGE',
            '-DFA18_AMIGA_FAST_CORE',
            '-D__NOINLINE__', '-D__offsetof=__builtin_offsetof',
            '-I' + str(self.root / 'lib/gcc/m68k-amiga-elf' / self.version / 'include'),
            '-I' + str(vbcc / 'targets/m68k-amigaos/include'), '-I' + str(project / 'src'),
        ]
        if platform_define:self.flags.append('-D' + platform_define)
        # The legacy CRT declares these with its own va_list. The core has no
        # v* calls; its scalar CRT calls retain the existing stack ABI.
        self.flags += ['-fno-builtin-' + name for name in (
            'vprintf', 'vfprintf', 'vsprintf', 'vsnprintf', 'vscanf', 'vfscanf', 'vsscanf')]
        self.profile = None
        if profile is not None:
            from amiga_gcc_profile import GccArcProfile
            self.profile = GccArcProfile(profile, project, self.version, self.flags)

    def uses(self, source):
        # The region probe passes DynamicsState values through its hooks.
        # Keep it with the core's compiler and struct calling convention.
        return source in self.sources or (source.parent == self.project / 'tools/native' and
            source.name in {'native_division_test.c', 'native_storage_test.c',
                            'native_region_dispatch_test.c'})

    def identity(self):
        return {'version': self.version, 'target': 'm68k-amiga-elf', 'flags': self.flags,
                'core_sources': sorted(p.relative_to(self.project).as_posix() for p in self.sources),
                'driver_sha256': hashlib.sha256(Path(__file__).read_bytes()).hexdigest(),
                'tools': {str(p): hashlib.sha256(p.read_bytes()).hexdigest()
                          for p in self.compiler_tools},
                'profile': self.profile.identity() if self.profile else None,
                'lto': {'flags': LTO_FLAGS,
                        'source_order': [p.relative_to(self.project).as_posix() for p in self.source_order]}
                       if self.lto else None}

    def output_path(self, source, target):
        return target.with_suffix('.lto.o') if self.lto and source in self.sources else target

    def compile(self, wrapper, target, env, source=None):
        assembly = target.with_suffix('.gcc.s')
        elf = target.with_suffix('.elf.o')
        flags = self.flags
        diagnostics = []
        core_lto = self.lto and source in self.sources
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
        if core_lto:
            # Keep ELF IR until the full core is available. It is not an Amiga
            # object and must never be handed to the Hunk linker or math audit.
            flags = [*flags, *LTO_FLAGS]
        commands = [
            [str(self.gcc), *flags, '-S', str(wrapper), '-o', str(assembly)],
            [str(self.assembler), '-m' + self.cpu, str(assembly), '-o', str(target if core_lto else elf)],
        ]
        if not core_lto:
            commands.append([str(self.vlink), '-r', '-bamigahunk', str(elf), '-o', str(target)])
        for command in commands:
            result = subprocess.run(command, cwd=self.project, env=env, capture_output=True, text=True)
            diagnostics += [result.stdout, result.stderr]
            if result.returncode:
                raise RuntimeError('GCC core compilation failed:\n' + ''.join(diagnostics))
        # LTO consumes the assembled IR, never its much larger ASCII spelling.
        # The trainer keeps ordinary assembly for counter metadata (lto=False).
        if core_lto:assembly.unlink()
        return ''.join(diagnostics)

    def combine(self, objects, target, env):
        """Lower ordered ELF IR into the actual Hunk audited/linked by vbcc."""
        if not self.lto or len(objects) != len(self.source_order):
            raise ValueError('LTO combination requires the complete ordered GCC core')
        digest = hashlib.sha256(json.dumps(self.identity(), sort_keys=True).encode())
        for path in objects:
            digest.update(path.read_bytes())
        signature = digest.hexdigest()
        stamp = target.with_suffix('.sha256')
        if target.is_file() and stamp.is_file() and stamp.read_text() == signature:
            return ''
        target.parent.mkdir(parents=True, exist_ok=True)
        response = target.with_suffix('.rsp')
        response.write_text('\n'.join('"' + path.as_posix() + '"' for path in objects) + '\n')
        elf = target.with_suffix('.elf.o')
        flags = [*self.flags, *LTO_FLAGS]
        if self.profile:
            from amiga_gcc_profile import PROFILE_FLAGS
            flags += PROFILE_FLAGS
        commands = [
            [str(self.gcc), *flags, '-flinker-output=nolto-rel', '-nostdlib', '-r',
             '@' + str(response), '-o', str(elf)],
            [str(self.vlink), '-r', '-bamigahunk', str(elf), '-o', str(target)],
        ]
        diagnostics = []
        for command in commands:
            result = subprocess.run(command, cwd=self.project, env=env, capture_output=True, text=True)
            diagnostics += [result.stdout, result.stderr]
            if result.returncode:
                raise RuntimeError('GCC core LTO failed:\n' + ''.join(diagnostics))
        stamp.write_text(signature)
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
