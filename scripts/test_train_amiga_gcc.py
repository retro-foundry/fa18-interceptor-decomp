"""Target counter words must remain tied to their exact metadata and extents."""
import struct
import unittest

from train_amiga_gcc import export_source, read_dump


class TrainingDumpTests(unittest.TestCase):
    def fixture(self):
        identifier = '01' * 32
        units = [{'index': 0, 'metadata': {'functions': [{'count': 2}, {'count': 1}]}}]
        metadata = {'identifier': identifier, 'units': units}
        raw = (struct.pack('>II', 0x46504732, 2) + bytes.fromhex(identifier) +
               struct.pack('>7I', 0, 0, 4, 0, 2, 1, 3) +
               struct.pack('>5I', 0, 1, 2, 0, 4))
        return metadata, raw

    def test_target_high_low_words_and_identity(self):
        metadata, raw = self.fixture()
        self.assertEqual(read_dump(raw, metadata), {(0, 0): [2, (1 << 32) + 3], (0, 1): [4]})
        source = export_source(metadata['units'], metadata['identifier'])
        self.assertIn('1179666226u,2u', source)
        self.assertIn('const uint32_t header[]', source)
        self.assertIn('fa18_profile_0_1', source)

    def test_bad_identity_extent_duplicate_and_truncation_are_rejected(self):
        metadata, raw = self.fixture()
        bad_identity = bytearray(raw)
        bad_identity[8] ^= 1
        bad_count = bytearray(raw)
        struct.pack_into('>I', bad_count, 48, 65535)
        duplicate = bytearray(raw)
        struct.pack_into('>I', duplicate, 72, 0)
        for data in [bytes(bad_identity), bytes(bad_count), bytes(duplicate), raw + b'\0']:
            with self.assertRaises(ValueError):
                read_dump(data, metadata)
        for length in range(len(raw)):
            with self.assertRaises(ValueError):
                read_dump(raw[:length], metadata)


if __name__ == '__main__':
    unittest.main()
