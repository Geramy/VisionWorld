"""python3 flared_test.py"""
import sys
import unittest
from pathlib import Path
from types import SimpleNamespace

try:
    import numpy as np
except ImportError:
    sys.exit(77)  # Skipped: only the programs that make people need it.

sys.path.insert(0, str(Path(__file__).parent))
from people.flared import repainted, ring  # noqa: E402

ROWS, COLUMNS, SIZE = 12, 40, 400
WAIST, HEM, LENGTH = 0.2, 0.8, 0.9
REPEAT = 0.1


def cone():
    """A skirt whose map is a straight rectangle that fills the picture."""
    points, uvs, faces = [], [], []
    for row in range(ROWS + 1):
        down = row / ROWS
        radius = WAIST + (HEM - WAIST) * down
        for column in range(COLUMNS + 1):
            turn = 2 * np.pi * column / COLUMNS
            points.append((radius * np.sin(turn), -np.sqrt(LENGTH ** 2 - (HEM - WAIST) ** 2) * down,
                           radius * np.cos(turn)))
            uvs.append((column / COLUMNS, 1 - down))
    for row in range(ROWS):
        for column in range(COLUMNS):
            first = row * (COLUMNS + 1) + column
            faces.append([(point, point) for point in (first, first + 1, first + COLUMNS + 2, first + COLUMNS + 1)])
    return SimpleNamespace(points=np.array(points), uvs=np.array(uvs), faces=faces)


def waves(line):
    """How often the pattern changes between light and dark along a line."""
    return int((np.diff((line > line.mean()).astype(int)) != 0).sum())


class Flared(unittest.TestCase):
    def test_finds_the_ring_of_a_cone(self):
        skirt = cone()
        along, start, length, inner, turn = ring(skirt, skirt.faces)
        self.assertEqual(along, 1)
        self.assertLess(length, 0)
        self.assertAlmostEqual(-length, LENGTH, places=2)
        self.assertAlmostEqual(inner + LENGTH, HEM * LENGTH / (HEM - WAIST), delta=0.05)
        self.assertAlmostEqual(turn, 2 * np.pi * (HEM - WAIST) / LENGTH, delta=0.05)

    def test_the_hem_shows_more_of_the_pattern_than_the_waist(self):
        at = (np.arange(SIZE) + 0.5) / SIZE / REPEAT * 2 * np.pi
        pixels = np.repeat((np.sin(at)[:, None] * np.sin(at)[None, :] * 0.5 + 0.5)[..., None], 4, axis=2)
        painted = repainted(pixels, cone(), (REPEAT, REPEAT))[..., 0]
        hem = np.mean([waves(painted[row]) for row in range(8, 40)])
        waist = np.mean([waves(painted[row]) for row in range(SIZE - 40, SIZE - 8)])
        self.assertGreater(hem / waist, 2.5)

    def test_leaves_the_rest_of_the_picture(self):
        skirt = cone()
        skirt.uvs = skirt.uvs * 0.5
        pixels = np.random.default_rng(1).random((SIZE, SIZE, 4))
        painted = repainted(pixels, skirt, (REPEAT, REPEAT))
        self.assertTrue((painted[SIZE // 2 + 1:] == pixels[SIZE // 2 + 1:]).all())
        self.assertFalse((painted[:SIZE // 2] == pixels[:SIZE // 2]).all())


if __name__ == "__main__":
    unittest.main()
