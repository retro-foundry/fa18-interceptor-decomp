"""Portable GCC arc feedback, checked against source bytes and the current CFG.

GCC's freestanding profile format is documented at
https://gcc.gnu.org/onlinedocs/gcc/Freestanding-Environments.html.
The metadata/record layout here is qualified against GCC 15.2.0 gcov-io.h
and libgcov-driver.c; other compiler versions require their own dataset.
"""
from __future__ import annotations

import ast
import gzip
import hashlib
import io
import json
from pathlib import Path
import re
import struct


PROFILE_FLAGS = ['-fprofile-use', '-Werror=missing-profile', '-Werror=coverage-mismatch']
TRAINING_FLAGS = ['-fprofile-arcs', '-ftest-coverage', '-fprofile-info-section']


def source_hash(path):
    """C translation normalizes CRLF; retain that identity across checkouts."""
    return hashlib.sha256(Path(path).read_bytes().replace(b'\r\n', b'\n')).hexdigest()


def semantic_flags(flags):
    """Installation/include paths differ across hosts; CFG checks remain exact."""
    return [flag for flag in flags if not flag.startswith(('-B', '-I'))]


def assembly_metadata(text):
    """Read compiler-emitted metadata, without interpreting executable bytes."""
    def longs(label):
        marker = label + ':\n'
        if text.count(marker) != 1:
            raise ValueError(f'Missing or ambiguous GCC profile label: {label}')
        values = []
        for line in text.split(marker, 1)[1].splitlines():
            if line.strip().startswith('.long'):
                values.append(line.strip().split(None, 1)[1])
            elif values:
                break
        return values

    if '.LPBX0:\n' not in text:
        return None
    info = longs('.LPBX0')
    if (len(info) != 17 or int(info[0]) != 1110782506 or info[1] != '0' or
            info[5] != '___gcov_merge_add' or any(x != '0' for x in info[6:15])):
        raise ValueError('Unsupported GCC arc profile layout; expected GCC 15.2.0')
    string = text.split(info[4] + ':\n', 1)[1].splitlines()[0].strip()
    if not string.startswith('.string'):
        raise ValueError('GCC profile filename is not a string')
    functions = []
    labels = longs(info[16])
    if len(labels) != int(info[15]) or len(set(labels)) != len(labels):
        raise ValueError('Inconsistent GCC profile function table')
    sizes = {name: int(size) for name, size in
             re.findall(r'\.comm\s+(___gcov0\.[^,\s]+),(\d+),2', text)}
    for label in labels:
        fields = longs(label)
        if len(fields) != 6 or fields[0] != '.LPBX0':
            raise ValueError(f'Invalid GCC arc function record: {label}')
        count = int(fields[4])
        if count < 0 or (count and sizes.get(fields[5]) != 8 * count):
            raise ValueError(f'Inconsistent GCC arc counter extent: {label}')
        functions.append({'name': label.removeprefix('___gcov_.'),
                          'ident': int(fields[1]) & 0xffffffff,
                          'line_checksum': int(fields[2]) & 0xffffffff,
                          'cfg_checksum': int(fields[3]) & 0xffffffff,
                          'count': count, 'counter_symbol': fields[5]})
    return {'version': int(info[0]), 'stamp': int(info[2]) & 0xffffffff,
            'checksum': int(info[3]) & 0xffffffff,
            'filename': ast.literal_eval(string.split(None, 1)[1]),
            'functions': functions}


def profile_bytes(metadata, functions):
    """Use current IDs/checksums only after names, CFGs and extents match."""
    actual = {f['name'] for f in metadata['functions']}
    if actual != set(functions):
        raise ValueError('GCC profile functions changed; collect fresh target training')
    maximum = 0
    for fn in metadata['functions']:
        saved = functions[fn['name']]
        values = saved['counts']
        if saved['cfg_checksum'] != fn['cfg_checksum'] or len(values) != fn['count']:
            raise ValueError(f'GCC profile CFG changed for {fn["name"]}; collect fresh target training')
        if any(type(value) is not int or value < 0 or value >= 1 << 64 for value in values):
            raise ValueError(f'Invalid GCC arc count for {fn["name"]}')
        maximum = max(maximum, max(values, default=0))
    word = lambda n: struct.pack('>I', n & 0xffffffff)
    data = bytearray(b''.join(word(n) for n in (
        0x67636461, metadata['version'], metadata['stamp'], metadata['checksum'],
        0xa1000000, 8, 1, maximum)))
    for fn in metadata['functions']:
        values = functions[fn['name']]['counts']
        data.extend(b''.join(word(n) for n in (
            0x01000000, 12, fn['ident'], fn['line_checksum'], fn['cfg_checksum'],
            0x01a10000, 8 * len(values))))
        for value in values:
            data.extend(word(value) + word(value >> 32))
    data.extend(word(0))
    return bytes(data)


class GccArcProfile:
    def __init__(self, path, project, version, flags):
        self.path = Path(path).resolve()
        self.project = Path(project).resolve()
        compressed = self.path.read_bytes()
        with gzip.GzipFile(fileobj=io.BytesIO(compressed)) as stream:
            data = stream.read(4 * 1024 * 1024 + 1)
        if len(data) > 4 * 1024 * 1024:
            raise ValueError('GCC profile dataset exceeds 4 MiB')
        self.data = json.loads(data)
        if (self.data.get('schema') != 1 or self.data.get('source_hash_format') != 'C-newlines-LF' or
                self.data.get('gcc_version') != version or
                self.data.get('target') != 'm68k-amiga-elf'):
            raise ValueError('GCC profile compiler/schema mismatch; collect fresh target training')
        if self.data['semantic_flags'] != semantic_flags(flags):
            raise ValueError('GCC profile compiler options changed; collect fresh target training')
        for name, expected in self.data['headers'].items():
            self._check_source(name, expected)
        self.sha256 = hashlib.sha256(compressed).hexdigest()

    def _check_source(self, name, expected):
        path = (self.project / name).resolve()
        if not path.is_relative_to(self.project / 'src'):
            raise ValueError(f'Profile source lies outside src: {name}')
        if source_hash(path) != expected:
            raise ValueError(f'GCC profile source changed: {name}; collect fresh target training')

    def materialize(self, source, assembly, destination):
        name = Path(source).resolve().relative_to(self.project).as_posix()
        if name not in self.data['units']:
            raise ValueError(f'GCC profile lacks source unit: {name}')
        unit = self.data['units'][name]
        self._check_source(name, unit['sha256'])
        metadata = assembly_metadata(Path(assembly).read_text())
        if metadata is None:
            if unit['functions']:
                raise ValueError(f'GCC profile function table missing: {name}')
            return False
        if Path(metadata['filename']).resolve() != Path(destination).resolve():
            raise ValueError(f'GCC profile output path mismatch: {name}')
        Path(destination).write_bytes(profile_bytes(metadata, unit['functions']))
        return True

    def identity(self):
        return {'sha256': self.sha256, 'gcc_version': self.data['gcc_version'],
                'format_driver_sha256': hashlib.sha256(Path(__file__).read_bytes()).hexdigest(),
                'source_units': len(self.data['units']), 'flags': PROFILE_FLAGS,
                'scope': 'Game core only; exact source/CFG checks and real target arc counts. Training is absent from the output.'}
