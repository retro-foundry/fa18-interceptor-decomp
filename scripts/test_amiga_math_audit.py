"""Verify the build guard rejects referenced wide helpers, not inert bytes."""
from pathlib import Path
import struct
import tempfile
import unittest
from amiga_math_audit import audit, references


def object_bytes(name, reference=True):
    text = name.encode('ascii')
    length = (len(text) + 3) // 4
    words = lambda *values: struct.pack('>' + 'I' * len(values), *values)
    return (words(999, 0, 1001, 0, 1007, ((129 if reference else 1) << 24) | length)
            + text.ljust(length * 4, b'\0') + (words(1, 0) if reference else words(0)) + words(0, 1010))


class MathAuditTests(unittest.TestCase):
    def test_real_references_are_rejected(self):
        with tempfile.TemporaryDirectory() as directory:
            path = Path(directory) / 'math.o'
            for name in ('__mulint64_020', '__divsint64_020', '__rshuint64', '_IEEEDPDiv'):
                path.write_bytes(object_bytes(name))
                self.assertEqual(references(path), {name})
                with self.assertRaises(ValueError):
                    audit([path])
            path.write_bytes(object_bytes('_native_simulation_delta'))
            self.assertEqual(audit([path])['objects_checked'], 1)

    def test_definitions_and_invalid_files(self):
        with tempfile.TemporaryDirectory() as directory:
            path = Path(directory) / 'math.o'
            path.write_bytes(object_bytes('__unused64', False))
            self.assertEqual(references(path), set())
            path.write_bytes(object_bytes('_ordinary')[:-2])
            with self.assertRaises(ValueError):
                audit([path])

    def test_short_relocations_preserve_following_references(self):
        with tempfile.TemporaryDirectory() as directory:
            path = Path(directory) / 'profiled.o'
            for kind in (1020,):
                for entries in ((2, 1, 0, 4, 0, 0), (2, 1, 0, 4, 1, 0, 8, 0)):
                    prefix = struct.pack('>5I', 999, 0, 1001, 0, kind)
                    relocations = struct.pack('>' + 'H' * len(entries), *entries)
                    for name in ('_ordinary', '__divsint64_020'):
                        path.write_bytes(prefix + relocations + object_bytes(name)[16:])
                        self.assertEqual(references(path), {name})
                        if '64' in name:
                            with self.assertRaises(ValueError):
                                audit([path])
                        else:
                            self.assertEqual(audit([path])['objects_checked'], 1)

    def test_short_relocation_lengths_are_bounded(self):
        with tempfile.TemporaryDirectory() as directory:
            path = Path(directory) / 'truncated.o'
            for kind in (1020,):
                prefix = struct.pack('>5I', 999, 0, 1001, 0, kind)
                complete = struct.pack('>6H', 2, 1, 0, 4, 0, 0)
                for length in range(len(complete)):
                    path.write_bytes(prefix + complete[:length])
                    with self.assertRaises(ValueError):
                        references(path)
                path.write_bytes(prefix + struct.pack('>2H', 65535, 0))
                with self.assertRaises(ValueError):
                    references(path)

    def test_pc_relative_relocations_use_longword_records(self):
        with tempfile.TemporaryDirectory() as directory:
            path = Path(directory) / 'profiled.o'
            prefix = struct.pack('>5I', 999, 0, 1001, 0, 1021)
            # Two target groups, matching the emitted PGO disk object.
            relocations = struct.pack('>8I', 2, 0, 412, 418, 1, 1, 424, 0)
            for name in ('_ordinary', '__divsint64_020'):
                path.write_bytes(prefix + relocations + object_bytes(name)[16:])
                self.assertEqual(references(path), {name})
                if '64' in name:
                    with self.assertRaises(ValueError):
                        audit([path])
                else:
                    self.assertEqual(audit([path])['objects_checked'], 1)
            for length in range(len(relocations)):
                path.write_bytes(prefix + relocations[:length])
                with self.assertRaises(ValueError):
                    references(path)


if __name__ == '__main__':
    unittest.main()
