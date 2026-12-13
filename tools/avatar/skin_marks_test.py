#!/usr/bin/env python3
"""Looks up places of the template's head in the marks of skin."""
import sys
import unittest
from pathlib import Path

try:
    import numpy as np
    import PIL  # noqa: F401
except ImportError:
    sys.exit(77)  # Skipped: only the programs that make people need them.

sys.path.insert(0, str(Path(__file__).parent))

from definition import Definition  # noqa: E402
from glb import Glb  # noqa: E402
from packing.person_mesh import numbers  # noqa: E402
from packing.skin_marks import is_face, marks  # noqa: E402


class SkinMarks(unittest.TestCase):
    @classmethod
    def setUpClass(cls):
        glb = Glb((Path(__file__).parent / "template/template.glb").read_bytes())
        head = next(node for node in glb.list("nodes") if node.get("name") == "Head")
        part = glb.list("meshes")[head["mesh"]]["primitives"][0]
        cls.points = numbers(glb, part["attributes"]["POSITION"]).astype(float)
        cls.uvs = numbers(glb, part["attributes"]["TEXCOORD_0"]).astype(float)
        cls.triangles = numbers(glb, part["indices"]).astype(int).reshape(-1, 3)
        cls.landmarks = Definition().landmarks

    def at(self, name):
        place = np.array(self.landmarks[name]["position"])
        return marks(self.uvs[[np.linalg.norm(self.points - place, axis=1).argmin()]])[0]

    def test_lips_are_wet_and_cheeks_are_not(self):
        self.assertGreater(self.at("lower_lip")[0], 0.5)
        self.assertEqual(self.at("left_jaw_angle")[0], 0)

    def test_the_nose_is_oily(self):
        self.assertGreater(self.at("nose_tip")[1], 0.8)

    def test_both_sides_are_alike(self):
        for place in ("ear_lobe", "eye_outer", "mouth_corner"):
            np.testing.assert_allclose(self.at(f"left_{place}"), self.at(f"right_{place}"), atol=0.05)

    def test_light_gets_through_ears_but_not_through_the_forehead(self):
        self.assertGreater(self.at("left_ear_lobe")[2], 0.3)
        self.assertEqual(self.at("forehead")[2], 0)

    def test_the_face_is_a_part_of_the_head(self):
        share = is_face(self.uvs, self.triangles).mean()
        self.assertGreater(share, 0.3)
        self.assertLess(share, 0.95)


if __name__ == "__main__":
    unittest.main()
