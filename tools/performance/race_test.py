#!/usr/bin/env python3
import unittest

import race


def rounds(before, now):
    return [({"town": one}, {"town": other}) for one, other in zip(before, now)]


class RaceTest(unittest.TestCase):
    def test_a_slower_clock_changes_nothing(self):
        head = "view,picture ms,corners ms,pixels ms,fixed work ms,fixed works\n"
        fast = race.read(f"{head}town,1.2,0.4,0.8,0.12,10.0\n")
        slow = race.read(f"{head}town,3.6,1.2,2.4,0.36,10.0\n")
        self.assertEqual(fast, slow)
        self.assertAlmostEqual(fast["town"], 1.2, places=4)

    def test_is_sure_only_when_chance_would_hardly_do_it(self):
        self.assertTrue(race.is_sure([-0.01] * 8))
        self.assertTrue(race.is_sure([0.2] * 8))
        self.assertFalse(race.is_sure([-0.5] * 7 + [0.01]))
        self.assertTrue(race.is_sure([-0.05] * 12 + [0.01]))

    def test_few_rounds_and_equal_times_are_never_sure(self):
        self.assertFalse(race.is_sure([-0.5] * 7))
        self.assertFalse(race.is_sure([-0.5]))
        self.assertFalse(race.is_sure([0.0] * 20))

    def test_compares_each_round_with_itself(self):
        drifting = [1.0, 1.2, 1.4, 1.6, 1.8, 2.0, 2.2, 2.4]
        line = race.told(rounds(drifting, [0.9 * time for time in drifting])).splitlines()[-1]
        self.assertTrue(line.startswith("town"))
        self.assertTrue(line.endswith("-10.0 %  sure"), line)

    def test_one_round_can_be_told(self):
        self.assertTrue(race.told(rounds([1.0], [0.5])).endswith("-50.0 %  NOT sure"))


if __name__ == "__main__":
    unittest.main()
