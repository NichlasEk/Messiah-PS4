#!/usr/bin/env python3
"""Compare native WAV metadata/PCM hashes with Python wave on local archives."""
import argparse
import io
import json
import pathlib
import struct
import subprocess
import wave


def check(probe, app):
    result = {}
    for stem in ('seffx', 'espeek'):
        folder = app / 'pc' / 'sound'
        idx_path, dta_path = folder / (stem + '.idx'), folder / (stem + '.dta')
        run = subprocess.run([str(probe), str(idx_path), str(dta_path)],
                             check=True, capture_output=True, text=True)
        rows = run.stdout.splitlines()
        index, payload = idx_path.read_bytes(), dta_path.read_bytes()
        assert len(rows) == len(index) // 128
        frames = 0
        for ordinal, row in enumerate(rows):
            offset, size = struct.unpack_from('<II', index, ordinal * 128 + 120)
            with wave.open(io.BytesIO(payload[offset:offset + size]), 'rb') as reader:
                metadata = (ordinal, reader.getnframes(), reader.getframerate(),
                            reader.getnchannels(), reader.getsampwidth() * 8)
                pcm = reader.readframes(reader.getnframes())
            values = row.split()
            assert tuple(map(int, values[:5])) == metadata, ordinal
            hash_value = 2166136261
            for byte in pcm:
                hash_value = ((hash_value ^ byte) * 16777619) & 0xffffffff
            assert hash_value == int(values[5], 16), ordinal
            frames += metadata[1]
        result[stem] = {'files': len(rows), 'source_frames': frames,
                        'metadata_and_pcm_hash': 'PASS'}
    return {'result': 'PASS', 'archives': result,
            'scope': 'All supplied WAVs against Python wave; no script ID or scheduling proof.'}


if __name__ == '__main__':
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('probe', type=pathlib.Path)
    parser.add_argument('app', type=pathlib.Path)
    args = parser.parse_args()
    print(json.dumps(check(args.probe.resolve(), args.app), indent=2))
