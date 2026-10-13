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


if __name__ == '__main__':
    unittest.main()
