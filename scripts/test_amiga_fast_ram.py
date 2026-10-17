"""Focused checks for strict executable memory requirements."""
from pathlib import Path
import struct
import tempfile
import unittest
from amiga_fast_ram import audit, linker_config


def words(*values):
    return struct.pack('>' + 'I' * len(values), *values)


class FastRamTests(unittest.TestCase):
    def test_memory_requirements(self):
        with tempfile.TemporaryDirectory() as directory:
            path = Path(directory) / 'game'
            header = words(1011, 0, 2, 0, 1)
            path.write_bytes(header + words(0x80000010, 0x80000020))
            self.assertEqual(audit(path)['bytes'], 192)
            path.write_bytes(header + words(0xc0000010, 5, 0x80000020))
            self.assertEqual(audit(path)['bytes'], 192)
            for descriptor in (0x10, 0x40000010):
                path.write_bytes(header + words(0x80000010, descriptor))
                with self.assertRaisesRegex(ValueError, 'segment 1'):
                    audit(path)
            path.write_bytes(header + words(0xc0000010, 6, 0x80000020))
            with self.assertRaisesRegex(ValueError, 'segment 0'):
                audit(path)

    def test_incomplete_header(self):
        with tempfile.TemporaryDirectory() as directory:
            path = Path(directory) / 'game'
            valid = words(1011, 0, 1, 0, 0, 0x80000010)
            for length in range(len(valid)):
                path.write_bytes(valid[:length])
                with self.assertRaises(ValueError):
                    audit(path)

    def test_toolchain_config_is_derived(self):
        with tempfile.TemporaryDirectory() as directory:
            root = Path(directory)
            (root / 'config').mkdir()
            original = root / 'config/aos68k'
            original.write_text('-cc=compiler %s\n-ld=linker %s\n-l2=linker %s\n')
            saved = original.read_bytes()
            output = root / 'derived.config'
            self.assertEqual(linker_config(root, output), '+' + str(output))
            self.assertEqual(original.read_bytes(), saved)
            derived = output.read_text()
            self.assertIn('-hunkattr .ctors=4', derived)
            self.assertIn('-hunkattr .dtors=4', derived)
            self.assertIn('-hunkattr .text.hot=4', derived)
            self.assertIn('-hunkattr .text.unlikely=4', derived)
            self.assertIn('-hunkattr .gcov_info=4', derived)
            self.assertTrue(derived.startswith('-cc=compiler %s\n'))


if __name__ == '__main__':
    unittest.main()
