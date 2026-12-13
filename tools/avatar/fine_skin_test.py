#!/usr/bin/env python3
"""Gives an even face fine color."""
import sys
import unittest
from pathlib import Path

try:
    import numpy as np
    import PIL  # noqa: F401
except ImportError:
    sys.exit(77)  # Skipped: only the programs that make people need them.

sys.path.insert(0, str(Path(__file__).parent))

from packing.fine_skin import with_fine_color  # noqa: E402
from packing.skin_marks import FACE, LIPS, MIDDLE  # noqa: E402

TONE = np.array([196, 150, 124])
METRES = 1.18  # How long the whole picture of skin is on a face.


def face(side=512):
    return np.full((side, side, 3), TONE, np.uint8)


class FineSkin(unittest.TestCase):
    @classmethod
    def setUpClass(cls):
        cls.found = with_fine_color(face(), *FACE, METRES).astype(int)

    def test_changes_skin_but_not_its_mean_color(self):
        self.assertGreater(self.found.std(axis=(0, 1)).min(), 2)
        self.assertLess(np.abs(self.found.mean(axis=(0, 1)) / TONE - 1).max(), 0.01)

    def test_leaves_lips_and_edges(self):
        u, v = ((np.array([LIPS[0][0], MIDDLE]) - FACE[0]) / (FACE[1] - FACE[0]) * 512).astype(int)
        self.assertLess(np.abs(self.found[v - 4:v + 4, u - 4:u + 4] - TONE).max(), 6)
        self.assertLess(np.abs(self.found[:, 0] - TONE).max(), 6)

    def test_is_the_same_each_time(self):
        np.testing.assert_array_equal(self.found, with_fine_color(face(), *FACE, METRES))

    def test_holds_back_where_there_is_something_already(self):
        stripes = face()
        stripes[:, ::8] = TONE // 2
        change = with_fine_color(stripes, *FACE, METRES).astype(int) - stripes
        self.assertLess(change[:, 4::8].std(), (self.found[:, 4::8] - TONE).std() / 2)


if __name__ == "__main__":
    unittest.main()
