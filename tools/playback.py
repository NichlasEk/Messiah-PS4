"""Diagnostic texture clock; rate is explicit, not an inferred game constant."""
import math


class Playback:
    def __init__(self, fps=0, start=0):
        if not math.isfinite(fps) or fps < 0 or start < 0:
            raise ValueError('invalid playback rate or start frame')
        self.fps = fps
        self.position = float(start)
        self.paused = False

    def advance(self, seconds):
        if not math.isfinite(seconds) or seconds < 0:
            raise ValueError('invalid playback interval')
        if not self.paused:
            self.position += seconds * self.fps

    def step(self, delta):
        self.paused = True
        self.position = max(0, math.floor(self.position) + delta)

    def frame(self, count):
        if count <= 0:
            raise ValueError('empty sequence')
        return math.floor(self.position) % count
