#!/usr/bin/env python3
import subprocess
import tempfile
import unittest
from pathlib import Path

from lost_tests import LostTests

TWO = "TEST(Land, IsFlat) {}\nTEST_F(Land,\n       HasAnOwner) {}\n"


class LostTestsTest(unittest.TestCase):
    def setUp(self):
        self.folder = tempfile.TemporaryDirectory()
        self.addCleanup(self.folder.cleanup)
        self.git("init", "--quiet")
        self.commit("Add land", TWO)

    def git(self, *arguments):
        subprocess.run(["git", "-C", self.folder.name, "-c", "user.name=T", "-c", "user.email=t@t",
                        "-c", "commit.gpgsign=false", *arguments], check=True)

    def commit(self, message, text, file="LandTest.cpp"):
        (Path(self.folder.name) / file).write_text(text, encoding="utf-8")
        self.git("add", "-A")
        self.git("commit", "--quiet", "--allow-empty", "-m", message)

    def lost(self, commits="HEAD~1..HEAD"):
        return [name for names in LostTests(self.folder.name).in_range(commits).values()
                for name in names]

    def test_finds_a_test_that_is_gone(self):
        self.commit("Make land round", "TEST_F(Land,\n       HasAnOwner) {}\n")
        self.assertEqual(self.lost(), ["IsFlat"])

    def test_finds_one_with_its_name_on_the_next_line(self):
        self.commit("Make land free", "TEST(Land, IsFlat) {}\n")
        self.assertEqual(self.lost(), ["HasAnOwner"])

    def test_finds_one_in_the_middle_of_a_range(self):
        self.commit("Make land round", "")
        self.commit("Say more", "// land\n")
        self.assertEqual(self.lost("HEAD~2..HEAD"), ["HasAnOwner", "IsFlat"])

    def test_accepts_one_that_the_message_names(self):
        self.commit("Make land round\n\nWithout IsFlat, as no land is.", TWO.split("\n", 1)[1])
        self.assertEqual(self.lost(), [])

    def test_accepts_one_that_moved(self):
        self.commit("Split", TWO.split("\n", 1)[1])
        self.git("reset", "--quiet", "--soft", "HEAD~1")
        self.commit("Split", "TEST(Ground, IsFlat) {}\n", "GroundTest.cpp")
        self.assertEqual(self.lost(), [])


if __name__ == "__main__":
    unittest.main()
