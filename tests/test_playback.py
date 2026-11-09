import unittest
from tools.playback import Playback


class PlaybackTests(unittest.TestCase):
    def test_rate_independent_of_render_frequency(self):
        a,b=Playback(16),Playback(16)
        for _ in range(32):a.advance(1/32)
        for _ in range(128):b.advance(1/128)
        self.assertEqual(a.frame(100),16)
        self.assertEqual(a.frame(100),b.frame(100))

    def test_pause_resume_step_and_wrap(self):
        p=Playback(10,4)
        p.step(1)
        p.advance(100)
        self.assertEqual(p.frame(5),0)
        p.paused=False
        p.advance(.2)
        self.assertEqual(p.frame(5),2)
        p.step(-100)
        self.assertEqual(p.frame(5),0)

    def test_invalid_clock_input(self):
        for rate in [-1,float('nan'),float('inf')]:
            with self.assertRaises(ValueError):Playback(rate)
        with self.assertRaises(ValueError):Playback().advance(-1)
        with self.assertRaises(ValueError):Playback().frame(0)
