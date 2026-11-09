"""Bounded reader for the supplied Messiah STM paletted frame sequences."""
import struct
from pathlib import Path, PureWindowsPath


class Stm:
    def __init__(self, data):
        if len(data) < 20:
            raise ValueError('truncated STM header')
        self.data = data
        self.count, self.width, self.height, self.base, palette = struct.unpack_from('<5I', data)
        if not self.count or not self.width or not self.height:
            raise ValueError('empty STM')
        if self.width * self.height > 16_777_216:
            raise ValueError('STM frame exceeds pixel limit')
        if palette != 20 + self.count * 4 or self.base != palette + 768 or self.base > len(data):
            raise ValueError('invalid STM table/palette layout')
        self.palette = data[palette:self.base]
        self.offsets = list(struct.unpack_from(f'<{self.count}I', data, 20)) + [len(data)-self.base]
        if self.offsets[0] != 0 or any(a >= b for a, b in zip(self.offsets, self.offsets[1:])):
            raise ValueError('invalid STM frame offsets')

    def frame(self, index):
        if not 0 <= index < self.count:
            raise ValueError('STM frame index outside sequence')
        pos, end = (self.base + self.offsets[i] for i in (index, index+1))
        out = bytearray()
        limit = self.width * self.height
        while pos < end:
            count = struct.unpack_from('b', self.data, pos)[0]
            pos += 1
            if not count or len(out) + abs(count) > limit:
                raise ValueError('invalid STM run length')
            size = 1 if count < 0 else count
            if pos + size > end:
                raise ValueError('truncated STM run')
            out.extend(self.data[pos:pos+size] * (-count if count < 0 else 1))
            pos += size
        if len(out) != limit:
            raise ValueError('STM frame pixel count mismatch')
        return bytes(out)


def resolve_external(source, raw):
    """Resolve the observed PC/3DXPRJ references locally, without traversal."""
    if not raw.endswith(b'\0') or b'\0' in raw[:-1]:
        raise ValueError('invalid external texture name')
    name = PureWindowsPath(raw[:-1].decode('latin1'))
    if name.drive or name.root or len(name.parts) != 3 or tuple(p.casefold() for p in name.parts[:2]) != ('pc', '3dxprj'):
        raise ValueError('unsupported external texture path')
    if name.name in ('.', '..') or name.suffix.casefold() != '.stm':
        raise ValueError('unsupported external texture file')
    candidates = [p for p in Path(source).parent.iterdir() if p.name.casefold() == name.name.casefold() and p.is_file()]
    if len(candidates) != 1:
        raise ValueError('external texture missing or ambiguous')
    result = candidates[0]
    if result.resolve().parent != Path(source).parent.resolve():
        raise ValueError('external texture escapes model directory')
    return result


if __name__ == '__main__':
    import argparse
    import json
    parser = argparse.ArgumentParser(description='Validate every frame in local STM sequences; output metadata only.')
    parser.add_argument('directory', type=Path)
    args = parser.parse_args()
    paths = sorted(p for p in args.directory.iterdir() if p.suffix.casefold() == '.stm' and p.is_file())
    if not paths:
        parser.error('no STM files found')
    rows = []
    for path in paths:
        row = {'file': path.name}
        try:
            sequence = Stm(path.read_bytes())
            for index in range(sequence.count):
                sequence.frame(index)
            row.update(frames=sequence.count, width=sequence.width, height=sequence.height)
        except (OSError, ValueError) as error:
            row['error'] = str(error)
        rows.append(row)
    print(json.dumps(rows, indent=2))
    raise SystemExit(any('error' in row for row in rows))
