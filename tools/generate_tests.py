import json
import os
import struct
from argparse import ArgumentParser
from dataclasses import dataclass

TEST_CASE_HEADER = b'TSTH'
TEST_CASE_FOOTER = b'TSTF'

BINARY_VER_MAJOR = 1
BINARY_VER_MINOR = 0

@dataclass
class TestCase:
    name: bytes
    rkg_path: bytes
    krkg_path: bytes
    target_frame: int

    @classmethod
    def from_json(cls, key, value, json_dir):
        rkg_path = os.path.abspath(os.path.join(json_dir, value['rkgPath']))
        krkg_path = os.path.abspath(os.path.join(json_dir, value['krkgPath']))
        return cls(
            name=key.encode() + b'\x00',
            rkg_path=rkg_path.encode() + b'\x00',
            krkg_path=krkg_path.encode() + b'\x00',
            target_frame=value['targetFrame'],
        )

def generate_tests(filename = 'testCases.json', out_filename = 'out/testCases.bin'):
    json_dir = os.path.dirname(os.path.abspath(filename))

    # Parse test cases from JSON
    tests = []

    with open(filename, encoding='utf-8') as f:
        data = json.load(f)

        for key, value in data.items():
            tests.append(TestCase.from_json(key, value, json_dir))

    # Generate binary (enforce big-endian)
    os.makedirs(os.path.dirname(os.path.abspath(out_filename)), exist_ok=True)
    with open(out_filename, 'wb') as f:
        # Number of test cases
        f.write(struct.pack('>H', len(tests)))

        # Major version
        f.write(struct.pack('>H', BINARY_VER_MAJOR))

        # Minor version
        f.write(struct.pack('>H', BINARY_VER_MINOR))

        for test in tests:
            # Alignment check header
            f.write(struct.pack('>4s', TEST_CASE_HEADER))

            # Total memory size for this test case (excluding header/footer)
            name_len = len(test.name)
            rkg_len = len(test.rkg_path)
            krkg_len = len(test.krkg_path)
            total_size = 2 + name_len + 2 + rkg_len + 2 + krkg_len + 2
            f.write(struct.pack('>H', total_size))

            # Test name
            f.write(struct.pack('>H', name_len))
            f.write(struct.pack('>' + str(name_len) + 's', test.name))

            # RKG
            f.write(struct.pack('>H', rkg_len))
            f.write(struct.pack('>' + str(rkg_len) + 's', test.rkg_path))

            # KRKG
            f.write(struct.pack('>H', krkg_len))
            f.write(struct.pack('>' + str(krkg_len) + 's', test.krkg_path))

            # Total frames of run sync expected
            f.write(struct.pack('>H', test.target_frame))

            # Alignment check footer
            f.write(struct.pack('<4s', TEST_CASE_FOOTER))

if __name__ == '__main__':
    parser = ArgumentParser(description="Generate test cases binary file")
    parser.add_argument('input', help="Path to the .json file")
    parser.add_argument('output', help="Path to the .bin file")
    args = parser.parse_args()
    generate_tests(args.input, args.output)
