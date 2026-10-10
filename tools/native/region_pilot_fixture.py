"""Load the recorded region pilot earned through ordinary mission saves."""
import hashlib
import json
from pathlib import Path


ROOT = Path(__file__).resolve().parents[2]
FIXTURE = ROOT / 'tools/native/fixtures/region-flight-pilot.json'


def load_region_pilot():
    metadata = json.loads(FIXTURE.read_text())
    config = bytes.fromhex(metadata['config_hex'])
    assert metadata['schema'] == 1 and len(config) == 78
    assert hashlib.sha256(config).hexdigest() == metadata['config_sha256']
    assert config[:4] == b'\0\1\0\0' and config[21] == 1
    for name, digest in metadata['input_sha256_lf'].items():
        assert hashlib.sha256((ROOT / name).read_bytes().replace(b'\r\n', b'\n')).hexdigest() == digest, name
    return config

