"""Observed Messiah formats; unknown fields deliberately left uninterpreted."""
import struct


def cstring(data):
    end = data.find(b'\0')
    if end < 0:
        raise ValueError('unterminated name')
    value = data[:end].decode('ascii')
    if not value or any(ord(c) < 32 for c in value):
        raise ValueError('invalid name')
    return value


def read_index(data, payload_size):
    if not data or len(data) % 128:
        raise ValueError('index must contain complete 128-byte records')
    rows = []
    for start in range(0, len(data), 128):
        record = data[start:start + 128]
        # Name terminates before opaque metadata; its capacity is not yet known.
        name = cstring(record[:120])
        offset, size = struct.unpack_from('<II', record, 120)
        if offset > payload_size or size > payload_size - offset:
            raise ValueError('entry outside payload')
        rows.append({'name': name, 'offset': offset, 'size': size})
    return rows


def read_scene(data):
    if len(data) < 8:
        raise ValueError('truncated scene')
    count, marker, unknown = struct.unpack_from('<HHI', data)
    if marker != 127 or len(data) != 8 + count * 36:
        raise ValueError('unsupported scene layout')
    rows = []
    for i in range(count):
        record = data[8 + i * 36:8 + (i + 1) * 36]
        index = struct.unpack_from('<I', record)[0]
        name = cstring(record[4:20])
        if index != i or not name.lower().endswith('.3dx'):
            raise ValueError('unexpected scene record')
        rows.append({'index': index, 'name': name,
                     'unknown_tail_hex': record[20:].hex()})
    return {'unknown_header': unknown, 'entries': rows}
