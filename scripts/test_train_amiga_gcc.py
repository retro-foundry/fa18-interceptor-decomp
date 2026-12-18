"""Target counter words must remain tied to their exact metadata and extents."""
import struct
import unittest
import hashlib
from pathlib import Path
from tempfile import TemporaryDirectory

from train_amiga_gcc import checked_capture, equivalent_state_dumps, export_source, read_dump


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

    def test_complete_state_accepts_only_matching_relocations(self):
        with TemporaryDirectory() as directory:
            paths = [Path(directory)/name for name in ('reference', 'training')]
            bases = [(0x01000000, 0x01200000), (0x02200000, 0x02500000)]
            states = [bytearray(0x100000), bytearray(0x100000)]
            for state, (low, source) in zip(states, bases):
                struct.pack_into('>I', state, 7, low + 0x1234)
                struct.pack_into('>I', state, 0x80010, source + 0x4321)
            def write_states():
                for path, addresses, state in zip(paths, bases, states):
                    path.write_bytes(struct.pack('>II', *addresses) + state)
                return [{'ram': hashlib.sha256(state).hexdigest()} for state in states]
            digest, relocated = equivalent_state_dumps(*paths, write_states())
            self.assertEqual(relocated, 2)
            canonical = bytearray(0x100000)
            struct.pack_into('>I', canonical, 7, 0x1234)
            struct.pack_into('>I', canonical, 0x80010, 0xc04321)
            self.assertEqual(digest, hashlib.sha256(canonical).hexdigest())
            states[1][0x300] = 1
            with self.assertRaisesRegex(ValueError, 'non-pointer RAM'):
                equivalent_state_dumps(*paths, write_states())

    def test_catchup_capture_requires_the_matching_interval_and_pages(self):
        metadata, raw = self.fixture()
        with TemporaryDirectory() as directory:
            raw_path, reference, training = (Path(directory)/name for name in ('arcs', 'reference', 'training'))
            raw_path.write_bytes(raw)
            line = ('fog=0 interval=8 pal=1000 physics=1200 worlds=150 '
                    'violations=0 planes=0 assisted=0 ram=identical pixels=pages\n')
            reference.write_text(line)
            training.write_text(line + 'GCC target arc counters exported\n')
            counts, identity = checked_capture(metadata, raw_path, reference, training, None, None, 8)
            self.assertEqual(counts, read_dump(raw, metadata))
            self.assertEqual(identity['physics'], 1200)
            self.assertEqual(identity['worlds'], 150)
            with self.assertRaisesRegex(ValueError, 'workload did not complete'):
                checked_capture(metadata, raw_path, reference, training, None, None, 1)
            training.write_text(line.replace('pixels=pages', 'pixels=other') + 'GCC target arc counters exported\n')
            with self.assertRaisesRegex(ValueError, 'indexed pages'):
                checked_capture(metadata, raw_path, reference, training, None, None, 8)


if __name__ == '__main__':
    unittest.main()
