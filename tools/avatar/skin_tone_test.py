#!/usr/bin/env python3
"""Evens the legs of a small picture of skin, and paints hairs."""
import sys
import unittest
from pathlib import Path

try:
    import numpy as np
    import PIL  # noqa: F401
except ImportError:
    sys.exit(77)  # Skipped: only the programs that make people need them.

sys.path.insert(0, str(Path(__file__).parent))

from people.brows import Brow, picture  # noqa: E402
from people.hair_strokes import Strokes  # noqa: E402
from people.skin_tone import AMOUNT, LIDS, MIDDLE, evened, in_face, past_edges, with_light_lids  # noqa: E402

USUAL, RED = np.array([0.8, 0.6, 0.5]), np.array([0.8, 0.4, 0.3])


class SkinTone(unittest.TestCase):
    def setUp(self):
        self.colors = np.tile(USUAL, (256, 256, 1)).astype(np.float32)
        self.colors[160:] = RED
        self.colors[200, 100] *= 0.5  # A mole.
        self.legs, self.trunk = np.zeros((256, 256), np.float32), np.zeros((256, 256), np.float32)
        self.legs[160:], self.trunk[:120] = 1, 1
        self.evened = evened(self.colors, self.legs, self.trunk)

    def test_red_legs_come_close_to_the_trunk(self):
        np.testing.assert_allclose(self.evened[240, 50], RED * (USUAL / RED) ** AMOUNT, atol=0.01)

    def test_the_rest_stays(self):
        np.testing.assert_array_equal(self.evened[:160], self.colors[:160])

    def test_moles_stay(self):
        self.assertLess(self.evened[200, 100].sum(), 0.6 * self.evened[200, 110].sum())

    def test_legs_go_on_only_outside_the_skin(self):
        legs, skin = np.zeros((64, 64)), np.zeros((64, 64))
        legs[20:40, 20:40], skin[0:40, 20:40] = 1, 1
        wide = past_edges(legs, skin, pixels=4)
        self.assertEqual((wide[43, 30], wide[44, 30], wide[18, 30]), (1, 0, 0))


class Hairs(unittest.TestCase):
    def test_a_dot_is_where_it_was_asked_for(self):
        strokes = Strokes(32, 16)
        strokes.dots(np.array([[20.0, 5.0]]), 2.0)
        high, wide = np.unravel_index(np.argmax(strokes.picture((0, 0, 0))[..., 3]), (16, 32))
        self.assertLessEqual(abs(wide + 0.5 - 20) + abs(high + 0.5 - 5), 3)

    def test_a_fuller_brow_covers_more(self):
        thin, full = (picture(Brow(full=amount))[..., 3].mean() for amount in (0.4, 1.2))
        self.assertGreater(full, 1.5 * thin)

    def test_no_hair_is_cut_at_the_edge(self):
        solid = picture(Brow(thick=0.0112, full=1.5))[..., 3]
        self.assertLess(max(solid[0].max(), solid[-1].max(), solid[:, 0].max(), solid[:, -1].max()), 0.01)


class LidsTest(unittest.TestCase):
    def test_dark_lids_come_close_to_the_cheeks_and_keep_their_lines(self):
        colors = np.full((1024, 1024, 3), 0.7, np.float32)
        lids = in_face(1024, LIDS)[..., None]
        colors *= 1 - 0.3 * (lids > 0)
        row, column = round(1024 * (MIDDLE + LIDS[0, 1])), round(1024 * LIDS[0, 0])
        colors[row] *= 0.9
        light = with_light_lids(colors, 1.0)
        self.assertGreater(light[row + 1, column, 0], 0.66)
        self.assertLess(light[row, column, 0], 0.95 * light[row + 1, column, 0])
        np.testing.assert_array_equal(light[lids[..., 0] == 0], colors[lids[..., 0] == 0])


if __name__ == "__main__":
    unittest.main()
