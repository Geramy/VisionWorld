#!/usr/bin/env python3
import unittest

from every_shader import shaders_in
from shader_table import Run, changes, gain, price, raced, ranking

HEAD = ("view,shader,draws,corners,seen pixels,covered pixels,ms for 1M pixels,spread,ms for 1M even pixels,"
        "ms for 1M corners,look ms,without ms,picture ms\n")
TEXT = (f"People to draw: 16, and 1.5 in the order of the files\n{HEAD}"
        'town,"(whole)",0,0,0,0,0,0,0,0,0.5,0,0.8\n'
        'town,"sky_vertex > sky_fragment",1,3,2000000,6000000,0.10,0.01,0.01,99,0.2,0.2,0.8\n'
        'town,"land_vertex > land_fragment",4,500000,3000000,6000000,0.15,0.01,0.01,0.2,0.3,0.3,0.8\n'
        "\nshader,instructions,registers\nsky_fragment,396,24\nland_fragment,3553,103\n")


class ShaderTableTest(unittest.TestCase):
    def test_reads_both_tables(self):
        run = Run.read(TEXT)
        self.assertEqual(len(run.times), 3)
        self.assertEqual(run.counts["sky_fragment"], {"instructions": 396, "registers": 24})

    def test_a_handful_of_corners_has_no_price(self):
        run = Run.read(TEXT)
        self.assertEqual(price(run.times["town", "sky_vertex > sky_fragment"])[1], 0.0)
        self.assertAlmostEqual(price(run.times["town", "land_vertex > land_fragment"])[1], 0.1)

    def test_glass_costs_by_being_there(self):
        row = {"shader": "a > b (see-through)", "look ms": "0.01", "without ms": "0.06"}
        self.assertEqual(gain(row), 0.06)
        self.assertEqual(gain(row | {"shader": "a > b"}), 0.01)

    def test_the_dearest_comes_first_and_the_sum_is_compared(self):
        text = ranking(Run.read(TEXT))
        self.assertLess(text.index("land_fragment"), text.index("sky_fragment"))
        self.assertIn("0.750 all alone, -6 %", text)

    def test_the_same_run_has_no_changes(self):
        self.assertEqual(changes(Run.read(TEXT), Run.read(TEXT)), "No shader changed by more than the spread.")

    def test_names_a_change_beyond_the_spread_only(self):
        small = Run.read(TEXT.replace("0.10,0.01", "0.11,0.01"))
        large = Run.read(TEXT.replace("0.10,0.01", "0.05,0.01"))
        self.assertEqual(changes(Run.read(TEXT), small), "No shader changed by more than the spread.")
        self.assertIn("sky_fragment: cheaper, 0.100 -> 0.050", changes(Run.read(TEXT), large))

    def test_names_every_change_of_a_count(self):
        now = Run.read(TEXT.replace("3553,103", "3553,96").replace("sky_fragment,396,24\n", ""))
        self.assertEqual(changes(Run.read(TEXT), now).splitlines(),
                         ["land_fragment: registers 103 -> 96", "sky_fragment: gone"])

    def test_names_pixels_and_corners(self):
        found = changes(Run.read(TEXT), Run.read(TEXT.replace("4,500000,3000000", "4,400000,2000000")))
        self.assertIn("3,000,000 -> 2,000,000 pixels seen", found)
        self.assertIn("500,000 -> 400,000 corners", found)

    def test_a_race_says_whether_the_runs_overlap(self):
        def runs(*times):
            return [Run.read(f'{HEAD}town,"(whole)",0,0,0,0,0,0,0,0,0,0,{time}\n') for time in times]

        self.assertTrue(raced(runs(1.0, 1.1, 0.9), runs(0.5, 0.6, 0.4)).endswith("-50.0 %"))
        self.assertTrue(raced(runs(1.0, 1.1, 0.9), runs(0.95, 1.2, 0.8)).endswith("-5.0 %, within the spread"))


    def test_finds_the_names_of_shaders_in_a_file(self):
        text = ("kernel void count(uint a) {}\nvertex Corner\nland_vertex (uint b) {}\n// fragment shader\n"
                'template <typename T>\nfragment float4 sky(T a) {}\ntemplate [[host_name("sky_plain")]] fragment float4 sky<P>(P);\n')
        self.assertEqual(shaders_in(text), {"count", "land_vertex", "sky_plain"})


if __name__ == "__main__":
    unittest.main()
