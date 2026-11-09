import unittest
import struct
import numpy as np
from tools.interactive_viewer import Camera, wheel_steps


class CameraTests(unittest.TestCase):
    def setUp(self):
        self.camera=Camera([(-1,-2,-3),(1,2,3)])

    def test_target_projects_to_center(self):
        c=self.camera
        view=c.matrix() @ np.append(c.target,1)
        np.testing.assert_allclose(view,[0,0,-c.distance,1],atol=1e-12)
        np.testing.assert_allclose(c.matrix()[:3,:3] @ c.matrix()[:3,:3].T,np.eye(3),atol=1e-12)

    def test_clamped_zoom_and_orbit(self):
        c=self.camera
        for _ in range(10):c.zoom(100)
        self.assertAlmostEqual(c.distance,c.radius*.02)
        c.orbit(0,10000)
        self.assertEqual(c.pitch,89)
        self.assertTrue(np.isfinite(c.matrix()).all())

    def test_pan_and_reset(self):
        c=self.camera
        c.move(1,0,0,.1)
        self.assertFalse(np.allclose(c.target,c.center))
        c.reset()
        np.testing.assert_equal(c.target,c.center)

    def test_z_up_preserves_handedness(self):
        c=Camera([(1,2,3),(0,0,0)],up='z')
        np.testing.assert_equal(c.points[0],[1,3,-2])


class WheelTests(unittest.TestCase):
    def test_precise_scroll_and_flipped_direction(self):
        event=bytearray(64)
        struct.pack_into('<f',event,32,.5)
        self.assertEqual(wheel_steps(event),.5)
        struct.pack_into('<I',event,24,1)
        self.assertEqual(wheel_steps(event),-.5)

    def test_integer_scroll_fallback(self):
        event=bytearray(64)
        struct.pack_into('<i',event,20,-2)
        self.assertEqual(wheel_steps(event),-2)
