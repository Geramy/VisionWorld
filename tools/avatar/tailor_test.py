"""python3 tailor_test.py"""
import json
import sys
import unittest
from pathlib import Path
from types import SimpleNamespace

try:
    import numpy as np
except ImportError:
    sys.exit(77)  # Skipped: only the programs that make people need it.

sys.path.insert(0, str(Path(__file__).parent))
from people.buried import SHARE, without_buried  # noqa: E402
from people.cast import cast  # noqa: E402
from people.parts import Part  # noqa: E402
from people.sewn_on import going_along  # noqa: E402
from tailor.chinos import level  # noqa: E402
from tailor.nets import filled, line, mirrored  # noqa: E402
from tailor.outlines import length_along, normals_at  # noqa: E402
from tailor.panels import held  # noqa: E402
from tailor.sewing import Needle  # noqa: E402
from tailor.shirt import panels_of, seams_of, welded  # noqa: E402
from tailor.shirt_cut import ShirtCut, cut_half, cut_sleeve  # noqa: E402
from tailor.weave import STRAIGHT, Weave, grouped  # noqa: E402

SIZE = SimpleNamespace(chest=0.95, waist=0.76, waist_height=0.2, hips=0.98, arm=0.32, pit=np.array([0.18, 0.46, 0]),
                       tip=np.array([0.16, 0.63, 0]), neck=np.array([0.062, 0.68, 0]))
CUT = ShirtCut(0.6, sleeve=0.2)


def shirt():
    """Front, back and sleeves as they are cut, with numbers for their points."""
    front, back = cut_half(SIZE, CUT, CUT.neck_drop), cut_half(SIZE, CUT, CUT.neck_drop_back)
    sleeve = cut_sleeve(SIZE, CUT, front.net[:front.pit + 1, -1])
    table, numbers, first = [mirrored(front.net), mirrored(back.net), sleeve, sleeve], [], 0
    for net in table:
        numbers.append(first + np.arange(net[..., 0].size).reshape(net.shape[:2]))
        first += numbers[-1].size
    return front, back, table, numbers


class Cutting(unittest.TestCase):
    def test_a_net_keeps_the_lines_around_it(self):
        top, bottom = line([0, 1], [1, 1.2], 5), line([0, 0], [1, 0], 5)
        left, right = line([0, 1], [0, 0], 4), line([1, 1.2], [1, 0], 4)
        net = filled(top, bottom, left, right)
        for found, wanted in ((net[0], top), (net[-1], bottom), (net[:, 0], left), (net[:, -1], right)):
            np.testing.assert_allclose(found, wanted, atol=1e-9)

    def test_a_sleeve_fits_the_arm_hole(self):
        front, _, table, _ = shirt()
        half = table[2].shape[1] // 2
        hole = length_along(front.net[:front.pit + 1, -1])[-1]
        self.assertAlmostEqual(length_along(table[2][0, :half + 1])[-1], hole, delta=0.002)

    def test_a_sewn_shirt_has_two_sides_for_each_seam_and_no_holes(self):
        front, back, table, numbers = shirt()
        seams = seams_of(numbers, front, back, True)
        points = np.zeros((numbers[-1].max() + 1, 3))
        now, places = welded(points, seams)
        np.testing.assert_array_equal(now[seams[:, 0]], now[seams[:, 1]])
        panels = panels_of([now[net] for net in numbers], table, front, back, None)
        faces = np.vstack([panel.faces() for panel in panels])
        edges = np.sort(np.stack([faces, np.roll(faces, -1, axis=1)], axis=-1).reshape(-1, 2), axis=1)
        _, count = np.unique(edges, axis=0, return_counts=True)
        self.assertLessEqual(count.max(), 2)
        columns = table[0].shape[1] + table[1].shape[1] - 2  # around the hem
        neck, cuffs = 4 * front.shoulder, 2 * (table[2].shape[1] - 1)
        self.assertEqual((count == 1).sum(), columns + neck + cuffs)
        self.assertEqual(len(places), now.max() + 1)

    def test_all_panels_are_seen_from_outside(self):
        front, back, table, numbers = shirt()
        for panel in panels_of(numbers, table, front, back, None):
            flat = np.zeros((numbers[-1].max() + 1, 3))
            flat[panel.net, :2] = panel.flat
            self.assertGreater(normals_at(flat, panel.faces())[panel.net][..., 2].min(), 0.9, panel.name)


class Sewing(unittest.TestCase):
    def test_stitches_of_a_mirrored_waistband_lie_below_its_edge(self):
        places = np.array([[0.05, y] for y in np.linspace(-0.01, 0.01, 201)])
        for edge in ([[0.0, 0], [0.1, 0]], [[0.1, 0], [0.0, 0]]):
            needle = Needle(places, 1)
            needle.stitches(needle.line(level(np.array(edge))), -0.004, long=0.01, share=2)
            self.assertAlmostEqual(places[needle.thread.argmax(), 1], -0.004, delta=0.0006)

    def test_pins_fade_from_the_waist_to_the_hem(self):
        np.testing.assert_allclose(held(np.array([0.0, 0.01, 0.065, 0.12, 0.3]), 0.01, 0.12), [1, 1, 0.5, 0, 0])


class Weaving(unittest.TestCase):
    def test_no_point_is_pulled_twice_at_once(self):
        numbers = np.arange(30).reshape(5, 6)
        weave = Weave()
        weave.add_net(numbers, np.stack(np.meshgrid(np.arange(6), np.arange(5)), axis=-1) * 0.01)
        pairs, lengths = weave.pairs(STRAIGHT)
        np.testing.assert_allclose(lengths, 0.01)
        self.assertEqual(sum(map(len, grouped(pairs))), len(pairs))
        for group in grouped(pairs):
            self.assertEqual(len(np.unique(pairs[group])), 2 * len(group))


class Wall:
    """Cloth that lies at z = 0."""

    def find_nearest(self, point, most):
        return (None,) * 4 if abs(point[2]) > most else ((point[0], point[1], 0), (0, 0, 1), 0, abs(point[2]))


class Buried(unittest.TestCase):
    def test_a_button_under_a_shirt_goes_and_the_cloth_stays(self):
        def square(wide, deep):
            return np.array([[0, 0, deep], [wide, 0, deep], [wide, wide, deep], [0, wide, deep]], float)

        points = np.vstack([square(0.5, -0.01), square(0.02, 0.004), square(0.02, 0.2)])
        faces = [[(first + k, first + k) for k in range(4)] for first in (0, 4, 8)]
        piece = Part("Clothes1", points, np.tile([0, 0, 1.0], (12, 1)), faces, points[:, :2], np.ones((12, 1)), None)
        self.assertLess(SHARE, 1)
        self.assertEqual(sorted({round(z, 3) for z in without_buried(piece, Wall()).points[:, 2]}), [-0.01, 0.2])


    def test_a_button_goes_along_with_the_cloth_below_its_middle(self):
        cloth = np.array([[0, 0, 0], [0.5, 0, 0], [0.5, 0.5, 0], [0, 0.5, 0]], float)
        points = np.vstack([cloth, cloth * 0.02 + [0.48, 0.48, 0.002]])
        faces = [[(first + k, 0) for k in range(4)] for first in (0, 4)]
        weights = np.eye(8)
        moved = going_along(points, weights, faces)
        self.assertTrue((moved[:4] == weights[:4]).all())
        self.assertTrue((moved[4:] == weights[2]).all())


class Sets(unittest.TestCase):
    def test_everybody_has_each_set_of_known_pieces(self):
        people = {wishes["name"]: wishes for wishes in cast()}
        known = json.loads((Path(__file__).parent / "people/slots.json").read_text(encoding="utf-8"))
        usual = [name for name in people if "." not in name]
        for name in usual:
            for worn in (people[f"{name}.{set_}"] for set_ in ("beach", "swim", "summer")):
                self.assertEqual(worn["skin"], people[name]["skin"])
                for piece in (*worn["clothes"], worn["sandals"]):
                    self.assertIn(piece, known)
        self.assertNotIn("skirts", people["emi.beach"])

    def test_the_wardrobe_numbers_each_piece_and_each_set_once(self):
        folder = Path(__file__).parent / "people"
        wardrobe = json.loads((folder / "wardrobe.json").read_text(encoding="utf-8"))
        slots = json.loads((folder / "slots.json").read_text(encoding="utf-8"))
        sets = {name.partition(".")[2] for name in (wishes["name"] for wishes in cast()) if "." in name}
        numbers = [piece["number"] for piece in wardrobe]
        self.assertEqual(numbers, sorted(set(numbers)))
        for piece in wardrobe:
            if piece["number"] < 200:
                self.assertEqual(slots[piece["name"]], piece["slot"])
            else:
                self.assertIn(piece["name"], sets)


if __name__ == "__main__":
    unittest.main()
