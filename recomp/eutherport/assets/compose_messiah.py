#!/usr/bin/env python3
"""Compose 'Faktura Ascension', an original 4-channel PAL ProTracker (.mod) cyberpunk/industrial loop for Messiah PS4."""
from pathlib import Path
import math
import random
import struct

rng = random.Random(2000)


def tone(cycles, wave, decay):
    return [wave(2 * math.pi * i / 32) * math.exp(-decay * i / (32 * cycles)) for i in range(32 * cycles)]


def sample(name, values, volume, loop_start=0, loop_len=1):
    pcm = bytes(round(max(-1.0, min(1.0, x)) * 126) % 256 for x in values)
    if len(pcm) % 2:
        pcm += b"\0"
    hdr = name.encode().ljust(22, b"\0") + struct.pack(">HBBHH", len(pcm) // 2, 0, volume, loop_start, loop_len)
    return hdr, pcm


def cyber_lead(t):
    # Gritty cyberpunk FM/sawtooth lead
    fm = math.sin(t + 1.4 * math.sin(2 * t))
    saw = (2.0 / math.pi) * (math.sin(t) - 0.5 * math.sin(2 * t) + 0.33 * math.sin(3 * t) - 0.25 * math.sin(4 * t))
    return 0.55 * fm + 0.45 * saw


def industrial_bass(t):
    # Punchy sub + resonant overtone
    raw = 0.72 * math.sin(t) + 0.42 * math.sin(2 * t) + 0.22 * math.sin(3 * t)
    return math.tanh(raw * 1.4)


def cherub_choir(t):
    # Eerie angelic/glassy pad
    return 0.62 * math.sin(t) + 0.24 * math.sin(2 * t) + 0.14 * math.sin(3 * t) + 0.08 * math.sin(5 * t)


samples = [
    sample("Cyber Lead", tone(96, cyber_lead, 3.6), 54),
    sample("Sub Bass", tone(72, industrial_bass, 2.8), 64),
    sample("Cherub Pad", tone(84, cherub_choir, 3.2), 40),
    sample("Ind Kick", [math.tanh(1.8 * math.exp(-i / 360) * math.sin(0.055 * i + 10 * (1 - math.exp(-i / 65)))) for i in range(2000)], 64),
    sample("Metal Snare", [math.tanh(1.5 * ((0.75 * rng.uniform(-1, 1) + 0.35 * math.sin(0.19 * i)) * math.exp(-i / 240))) for i in range(1600)], 54),
    sample("HiHat", [rng.uniform(-1, 1) * math.exp(-i / 65) for i in range(520)], 38),
]

patterns = []


def note(row, channel, inst, pitch, fx=0, param=0):
    period = round(3546895 / (32 * 440 * 2 ** ((pitch - 69) / 12)))
    period = max(113, min(856, period))
    patterns[-1][row * 16 + channel * 4 : row * 16 + channel * 4 + 4] = bytes(
        [period >> 8, period & 255, (inst << 4) | (fx & 0xF), param & 0xFF]
    )


# 16 bars (4 patterns) in dark D minor (Dm - Bb - C - A7 / Dm - Gm - Bb - A7)
chords = [
    (38, 50, 53, 57),  # Dm
    (34, 46, 50, 53),  # Bb
    (36, 48, 52, 55),  # C
    (33, 45, 49, 55),  # A7
    (38, 50, 53, 57),  # Dm
    (43, 55, 58, 62),  # Gm
    (34, 46, 50, 53),  # Bb
    (33, 45, 49, 52),  # A
]

lead_bars = [
    [(0, 62), (3, 65), (6, 69), (10, 67), (12, 65), (14, 64)],
    [(0, 62), (4, 58), (6, 62), (10, 65), (14, 62)],
    [(0, 64), (3, 67), (6, 72), (10, 71), (12, 67), (14, 64)],
    [(0, 61), (4, 64), (8, 69), (12, 67), (14, 64)],
    [(0, 74), (3, 72), (6, 69), (10, 65), (12, 69), (14, 72)],
    [(0, 70), (4, 67), (6, 70), (10, 74), (14, 70)],
    [(0, 69), (3, 65), (6, 62), (10, 65), (12, 69), (14, 70)],
    [(0, 69), (4, 64), (8, 61), (12, 64), (14, 69)],
]

for bar in range(8):
    if bar % 4 == 0:
        patterns.append(bytearray(1024))
    start = 16 * (bar % 4)
    bass_root, c0, c1, c2 = chords[bar]
    arp = [c0, c1, c2, c1]

    # Ch 0: Cyberpunk lead
    for beat, pitch in lead_bars[bar]:
        note(start + beat, 0, 1, pitch)

    # Ch 1: Driving 16th/8th industrial bass
    for beat, offset in [(0, 0), (2, 0), (3, 12), (6, 0), (8, 0), (10, 7), (12, 0), (14, 12)]:
        note(start + beat, 1, 2, bass_root + offset)

    # Ch 2: Eerie angelic arpeggio pad
    for i, beat in enumerate([0, 2, 4, 6, 8, 10, 12, 14]):
        note(start + beat, 2, 3, arp[(i + bar) % 4] + 12)

    # Ch 3: Industrial drums (132 BPM = F84)
    for beat in range(16):
        fx = 0xF if (bar == 0 and beat == 0) else 0
        param = 132 if (bar == 0 and beat == 0) else 0
        if beat in (0, 6, 8, 10):
            note(start + beat, 3, 4, 60, fx, param)
        elif beat in (4, 12):
            note(start + beat, 3, 5, 60, fx, param)
        elif beat % 2 == 0 or beat == 15:
            note(start + beat, 3, 6, 62, fx, param)

header = b"Faktura Ascension".ljust(20, b"\0") + b"".join(h for h, _ in samples) + bytes(30 * (31 - len(samples)))
order = bytes([2, 0, 0, 1]) + bytes(126) + b"M.K."
out_mod = Path(__file__).with_name("messiah-ascension.mod")
out_mod.write_bytes(header + order + b"".join(patterns) + b"".join(p for _, p in samples))
print(f"Wrote {out_mod} ({out_mod.stat().st_size} bytes)")
