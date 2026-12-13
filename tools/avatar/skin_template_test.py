#!/usr/bin/env python3
"""Checks skin_template.json against the skin of template.glb."""
import sys
import unittest
from collections import Counter
from pathlib import Path

try:
    import numpy as np
except ImportError:
    sys.exit(77)  # Skipped: only the programs that make people need it.

sys.path.insert(0, str(Path(__file__).parent))

from skin_places import skin_triangles  # noqa: E402
from skin_template import LAYOUT, patches  # noqa: E402

PATCHES = list(patches())


def parts_at(u, v):
    return {patch.part for patch in PATCHES
            if patch.cut[0] <= u <= patch.cut[2] and patch.cut[1] <= v <= patch.cut[3]} - {"face"}


class SkinTemplate(unittest.TestCase):
    def test_every_triangle_lies_in_one_part(self):
        found = Counter()
        for uv, _, _ in skin_triangles():
            corners = [parts_at(*corner) for corner in uv]
            together = set.intersection(*corners)
            self.assertEqual(len(together), 1, f"{uv * LAYOUT['grid']} {corners}")
            found[together.pop()] += 1
        self.assertEqual(set(found), {"body", "head", "hands", "feet", "mouth"})

    def test_places_are_found_again(self):
        for patch in PATCHES:
            u, v = np.mean((patch.cut[0], patch.cut[2])), np.mean((patch.cut[1], patch.cut[3]))
            np.testing.assert_allclose(patch.skin(*patch.place(u, v)), (u, v), atol=1e-9)

    def test_the_face_has_the_upper_half_to_itself(self):
        for patch in PATCHES:
            low, high = sorted((patch.start[1], patch.end[1]))
            self.assertTrue(high < 0.5 if patch.part == "face" else low > 0.5, patch)

    def test_the_parts_of_the_face_touch(self):
        face = LAYOUT["face"]
        self.assertEqual((face["across"][0], face["across"][-1]), (0, LAYOUT["side"]))
        for steps in (face["across"], face["down"]):
            self.assertEqual(steps, sorted(steps))


if __name__ == "__main__":
    unittest.main()
