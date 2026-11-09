"""Compare finite contact-vector math against bounded original x87 routines."""
import argparse
import ctypes as c
import hashlib
import json
import math
from pathlib import Path
import random
import struct


def compare(executable, library):
    import pefile
    from unicorn import Uc, UC_ARCH_X86, UC_MODE_32
    from unicorn.x86_const import UC_X86_REG_ESP, UC_X86_REG_EIP, UC_X86_REG_FPCW
    raw = executable.read_bytes()
    if hashlib.sha256(raw).hexdigest() != '4e4c223cd685df2a39dbef1f5817a24ebcd2f7624f48c4c5796e53c51307e7b1':
        raise ValueError('Unsupported executable')
    pe = pefile.PE(data=raw)
    image = pe.get_memory_mapped_image()
    uc = Uc(UC_ARCH_X86, UC_MODE_32)
    uc.mem_map(pe.OPTIONAL_HEADER.ImageBase, (len(image)+4095)&~4095)
    uc.mem_write(pe.OPTIONAL_HEADER.ImageBase, image)
    base = 0x10000000
    stack, trampoline, output = base+32768, base+61440, base+128
    stop = trampoline+6
    uc.mem_map(base, 65536)
    # Our return trampoline stores and pops ST(0), keeping the x87 stack clean.
    uc.mem_write(trampoline, b'\xdd\x1d'+struct.pack('<I', output))
    uc.reg_write(UC_X86_REG_FPCW, 0x37f)
    vector = c.c_float*2
    class State(c.Structure):
        _fields_ = [('angle', c.c_int16), ('face_angle', c.c_int16),
                    ('material_flags', c.c_uint32), ('valid', c.c_uint32)]
    native = c.CDLL(str(library.resolve()))
    native.messiah_collision_normalize.argtypes = [c.POINTER(c.c_float), c.POINTER(c.c_double)]
    native.messiah_collision_angle.argtypes = [c.POINTER(c.c_float), c.POINTER(c.c_float), c.POINTER(c.c_double)]
    native.messiah_collision_angles.argtypes = [c.POINTER(State)]+[c.POINTER(c.c_float)]*3

    def original(address, *args):
        uc.mem_write(stack, struct.pack('<'+'I'*(len(args)+1), trampoline, *args))
        uc.reg_write(UC_X86_REG_ESP, stack)
        uc.emu_start(address, stop, timeout=100_000, count=1000)
        if uc.reg_read(UC_X86_REG_EIP) != stop:
            raise ValueError('Original routine exceeded bound')
        return struct.unpack('<d', uc.mem_read(output, 8))[0]

    def original_normalize(v, address=base):
        uc.mem_write(address, bytes(v))
        length = original(0x420090, address)
        return bytes(uc.mem_read(address, 8)), length

    def original_angle(a, b):
        uc.mem_write(base, bytes(a))
        uc.mem_write(base+16, bytes(b))
        return original(0x44df80, base, base+16)

    rng = random.Random(420090)
    vectors = [(0., 0.), (-0., 0.), (1., 0.), (-1., 0.), (0., 1.), (0., -1.),
               (3., 4.), (2**-149, 0.), (2**-149, -2**-149), (3.4e38, -3.4e38)]
    # Raw finite float bit patterns cover normal/subnormal values and large
    # exponent differences without imposing a guessed game-coordinate scale.
    while len(vectors) < 2010:
        v = struct.unpack('<ff', struct.pack('<II', rng.getrandbits(32), rng.getrandbits(32)))
        if all(math.isfinite(x) for x in v):
            vectors.append(v)
    normalized = []
    max_length_relative_error = 0.
    for v in vectors:
        a = vector(*v)
        expected, length = original_normalize(a)
        actual_length = c.c_double()
        if native.messiah_collision_normalize(a, c.byref(actual_length)) or bytes(a) != expected:
            raise ValueError(f'Normalized float mismatch {v}')
        if not math.isclose(actual_length.value, length, rel_tol=1e-14, abs_tol=0.):
            raise ValueError(f'Length mismatch {v}')
        if length:
            max_length_relative_error = max(max_length_relative_error, abs(actual_length.value-length)/length)
        normalized.append(a)
    pairs = [(a, b) for a in normalized[:10] for b in normalized[:10]]
    pairs += [(normalized[i], normalized[(i+17)%len(normalized)]) for i in range(len(normalized))]
    pairs += [(vector(*vectors[i]), vector(*vectors[(i+1)%len(vectors)])) for i in range(len(vectors))]
    max_angle_error = 0.
    for a, b in pairs:
        expected = original_angle(a, b)
        actual = c.c_double()
        if native.messiah_collision_angle(a, b, c.byref(actual)):
            raise ValueError('Native angle rejected finite input')
        error = abs(actual.value-expected)
        max_angle_error = max(max_angle_error, error)
        if error > 1e-10 or int(actual.value) != int(expected):
            raise ValueError(f'Angle mismatch {list(a)}, {list(b)}: {actual.value}, {expected}')
    for i in range(len(vectors)):
        n, f, d = [vector(*vectors[(i+j)%len(vectors)]) for j in (0, 1, 2)]
        expected_vectors = [vector.from_buffer_copy(original_normalize(v)[0]) for v in (n, f, d)]
        expected_face = int(original_angle(expected_vectors[0], expected_vectors[1]))
        expected_angle = int(original_angle(expected_vectors[0], expected_vectors[2]))
        state = State(-7, -8, 0x12345678, 4)
        if native.messiah_collision_angles(c.byref(state), n, f, d) or (state.angle, state.face_angle, state.material_flags, state.valid) != (expected_angle, expected_face, 0x12345678, 7):
            raise ValueError(f'Composed contact angle mismatch {i}')
    return {'result': 'PASS', 'normalization_cases': len(vectors), 'angle_cases': len(pairs),
            'composed_angle_cases': len(vectors), 'max_length_relative_error': max_length_relative_error,
            'max_angle_absolute_error': max_angle_error,
            'scope': 'Finite synthetic contact vectors; normalized float bytes and truncated angles match. No contact detection, world simulation or gameplay proof.'}


if __name__ == '__main__':
    p = argparse.ArgumentParser(description=__doc__)
    p.add_argument('executable', type=Path)
    p.add_argument('library', type=Path)
    a = p.parse_args()
    print(json.dumps(compare(a.executable, a.library), indent=2))
