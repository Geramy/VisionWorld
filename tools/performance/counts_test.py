#!/usr/bin/env python3
import tempfile
import unittest
from pathlib import Path

import counts

TABLE = """# commit 12345678, made up
view,instructions,instructions +-%,draws
open land,1000,5.0,40
sky,200,1.0,0
"""


class CountsTest(unittest.TestCase):
    def setUp(self):
        self.before = counts.read(TABLE)
        self.shares = counts.allowed(TABLE)

    def test_reads_rows_and_where_they_come_from(self):
        self.assertEqual(self.before["open land"], {"instructions": 1000, "draws": 40})
        with tempfile.TemporaryDirectory() as folder:
            path = Path(folder) / "table.csv"
            path.write_text(TABLE)
            self.assertEqual(counts.commit_of(path), "12345678")

    def test_names_only_what_grew_beyond_the_spread(self):
        now = counts.read(TABLE.replace("1000,5.0,40", "1040,5.0,41"))
        found = counts.worse(self.before, now, self.shares)
        self.assertEqual([(each.view, each.count) for each in found], [("open land", "draws")])

    def test_less_work_is_never_worse(self):
        now = counts.read(TABLE.replace("1000,5.0,40", "10,5.0,4"))
        self.assertEqual(counts.worse(self.before, now, self.shares), [])

    def test_notices_work_where_there_was_none(self):
        now = counts.read(TABLE.replace("200,1.0,0", "200,1.0,3"))
        found = counts.worse(self.before, now, self.shares)
        self.assertEqual(str(found[0]), "sky: 0 -> 3 draws (new)")

    def test_new_views_have_nothing_to_compare_with(self):
        now = counts.read(TABLE + "cave,999999,1.0,999\n")
        self.assertEqual(counts.worse(self.before, now, self.shares), [])

    def test_measures_the_spread_of_one_version(self):
        again = counts.read(TABLE.replace("1000", "1030"))
        self.assertAlmostEqual(counts.spread([self.before, again])["open land"]["instructions"], 0.03)

    def test_keeps_a_table_with_its_spread(self):
        again = counts.read(TABLE.replace("1000", "1030"))
        text = counts.write(self.before, counts.spread([self.before, again]), "12345678", "2026-12-12")
        self.assertEqual(counts.read(text), self.before)
        self.assertEqual(counts.allowed(text)["open land"], {"instructions": 0.03, "draws": 0.0})
        self.assertEqual(counts.allowed(text)["sky"], {"instructions": counts.LEAST_SPREAD, "draws": 0.0})


if __name__ == "__main__":
    unittest.main()
