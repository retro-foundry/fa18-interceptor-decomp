"""Arc feedback must retain counts while rejecting source/CFG drift."""
import gzip
import json
from pathlib import Path
import struct
import tempfile
import unittest

from amiga_gcc_profile import GccArcProfile, assembly_metadata, profile_bytes, source_hash


class ProfileTests(unittest.TestCase):
    def metadata(self):
        return {'version': 1110782506, 'stamp': 7, 'checksum': 8, 'functions': [
            {'name': 'sample', 'ident': 9, 'line_checksum': 10, 'cfg_checksum': 11, 'count': 2}]}

    def test_counts_and_current_checksums_are_serialized(self):
        values = {'sample': {'cfg_checksum': 11, 'counts': [3, (1 << 32) + 5]}}
        raw = profile_bytes(self.metadata(), values)
        words = struct.unpack('>' + 'I' * (len(raw) // 4), raw)
        self.assertEqual(words[:8], (0x67636461, 1110782506, 7, 8, 0xa1000000, 8, 1, 5))
        self.assertEqual(words[8:15], (0x01000000, 12, 9, 10, 11, 0x01a10000, 16))
        self.assertEqual(words[15:], (3, 0, 5, 1, 0))

    def test_changed_cfg_extent_names_or_invalid_counts_are_rejected(self):
        for values in ({}, {'other': {'cfg_checksum': 11, 'counts': [1, 2]}},
                       {'sample': {'cfg_checksum': 12, 'counts': [1, 2]}},
                       {'sample': {'cfg_checksum': 11, 'counts': [1]}},
                       {'sample': {'cfg_checksum': 11, 'counts': [-1, 2]}},
                       {'sample': {'cfg_checksum': 11, 'counts': [1 << 64, 2]}},
                       {'sample': {'cfg_checksum': 11, 'counts': [True, 2]}}):
            with self.assertRaises(ValueError):
                profile_bytes(self.metadata(), values)

    def test_source_options_and_compiler_identity_are_checked(self):
        with tempfile.TemporaryDirectory() as directory:
            root = Path(directory)
            (root / 'src').mkdir()
            header = root / 'src/unit.h'
            header.write_bytes(b'void sample(void);\r\n')
            data = {'schema': 1, 'source_hash_format': 'C-newlines-LF',
                    'gcc_version': '15.2.0', 'target': 'm68k-amiga-elf',
                    'semantic_flags': ['-O3'], 'headers': {'src/unit.h': source_hash(header)}, 'units': {}}
            path = root / 'profile.json.gz'
            path.write_bytes(gzip.compress(json.dumps(data).encode()))
            header.write_bytes(b'void sample(void);\n')
            self.assertEqual(GccArcProfile(path, root, '15.2.0', ['-O3', '-Inew', '-Bnew']).identity()['source_units'], 0)
            for version, flags in [('15.1.0', ['-O3']), ('15.2.0', ['-O2'])]:
                with self.assertRaises(ValueError):
                    GccArcProfile(path, root, version, flags)
            header.write_text('void changed(void);\n')
            with self.assertRaisesRegex(ValueError, 'source changed'):
                GccArcProfile(path, root, '15.2.0', ['-O3'])

    def test_dataset_extent_is_bounded(self):
        with tempfile.TemporaryDirectory() as directory:
            path = Path(directory) / 'large.gz'
            path.write_bytes(gzip.compress(b' ' * (4 * 1024 * 1024 + 1)))
            with self.assertRaisesRegex(ValueError, 'exceeds'):
                GccArcProfile(path, directory, '15.2.0', [])

    def test_metadata_rejects_unsupported_or_missing_tables(self):
        self.assertIsNone(assembly_metadata('.text\n'))
        with self.assertRaises(ValueError):
            assembly_metadata('.LPBX0:\n.long 1\n.text\n')


if __name__ == '__main__':
    unittest.main()
