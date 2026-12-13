#!/usr/bin/env python3
"""Checks how heavy_loads.py reads what the programs say, and keeps its tables."""

import tempfile
import unittest
from pathlib import Path

import heavy_loads

SERVER = "Stopping.\nA step took 0.47 ms in the middle, 95 % of them below 1.14 ms, the longest 5.28 ms\n"
BOTS = ("Bot 1  40.2 kB/s\nBot 2  44.0 kB/s\nBot 3  41.0 kB/s\n"
        "Things: 3 bots knew up to 25600 after 6.02 s in the middle and 6.12 s at the latest, with 2086 kB received by then\n"
        "3 of 3 bots ok\n")


class HeavyLoadsTest(unittest.TestCase):
    def test_a_run_becomes_one_row(self):
        row = heavy_loads.told_by(SERVER, BOTS)
        self.assertEqual(row, {"step ms": 0.47, "95 % ms": 1.14, "longest ms": 5.28, "kB/s each": 41.0,
                               "all things after s": 6.02, "latest s": 6.12, "kB by then": 2086.0})

    def test_without_things_nobody_waits_for_them(self):
        self.assertEqual(heavy_loads.told_by(SERVER, "Bot 1  40.2 kB/s\n")["all things after s"], 0.0)

    def test_views_with_other_columns_share_a_table(self):
        rows = {"town": {"draws": 96.0}, "arriving": {"at most": 10264.0}}
        with tempfile.TemporaryDirectory() as folder:
            file = Path(folder) / "kept.csv"
            file.write_text(heavy_loads.table(rows))
            self.assertEqual(heavy_loads.read(file), rows)


if __name__ == "__main__":
    unittest.main()
