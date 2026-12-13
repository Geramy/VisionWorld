#!/usr/bin/env python3
"""Tries check_app.py on small made-up apps."""
import json
import plistlib
import subprocess
import sys
import tempfile
import unittest
from pathlib import Path

HERE = Path(__file__).resolve().parent
NAME = "Geramy"
LICENCE = (HERE.parents[1] / "third_party/notices/lemonade-nexus.txt").read_text()
COPYRIGHT = next(line for line in LICENCE.splitlines() if NAME in line)
PAGE = "https://github.com/Geramy/VisionWorld/blob/main/docs/"


class CheckAppTest(unittest.TestCase):
    def setUp(self):
        folder = tempfile.TemporaryDirectory()
        self.addCleanup(folder.cleanup)
        self.app = Path(folder.name) / "Made.app"
        self.app.mkdir()
        (self.app / "Assets.car").touch()
        (self.app / "ada.vwperson").touch()
        (self.app / "Info.plist").write_bytes(plistlib.dumps({
            "CFBundleIconName": "AppIcon", "CFBundleDisplayName": "Made",
            "ITSAppUsesNonExemptEncryption": False}))
        (self.app / "PrivacyInfo.xcprivacy").write_bytes(plistlib.dumps({}))
        self.show_licence(LICENCE)

    def show_licence(self, text, name="Lemonade Nexus"):
        (self.app / "Notices.json").write_text(json.dumps([{"name": name, "text": text}]))

    def refused(self):
        """What the check says, without a word when the app is fit."""
        check = subprocess.run([sys.executable, HERE / "check_app.py", self.app, NAME],
                               capture_output=True, text=True, check=False)
        self.assertEqual(check.returncode, 1 if check.stderr else 0)
        return check.stderr

    def test_the_licence_that_we_have_to_show_passes(self):
        self.assertEqual(self.refused(), "")

    def test_any_other_line_with_the_name_is_refused(self):
        for line in (NAME, COPYRIGHT + " ", " " + COPYRIGHT, COPYRIGHT.replace("2026", "2027"),
                     COPYRIGHT + ", " + NAME):
            with self.subTest(line=line):
                self.show_licence(LICENCE + "\n" + line)
                self.assertIn("Notices.json holds a private", self.refused())

    def test_the_name_of_a_library_is_searched_too(self):
        self.show_licence(LICENCE, NAME)
        self.assertIn("Notices.json holds a private", self.refused())

    def test_the_line_is_refused_in_any_other_file(self):
        (self.app / "Other.json").write_text(json.dumps([{"text": LICENCE}]))
        self.assertIn("Other.json holds a private", self.refused())

    def test_the_bare_name_is_refused_in_both_ways_to_keep_texts(self):
        for code in ("utf-8", "utf-16-le"):
            with self.subTest(code=code):
                (self.app / "Made").write_bytes(b"\0" + NAME.encode(code) + b"\0\0")
                self.assertIn("Made holds a private", self.refused())

    def test_our_own_pages_pass_and_other_pages_do_not(self):
        (self.app / "Made").write_text(PAGE)
        self.assertEqual(self.refused(), "")
        (self.app / "Made").write_text(PAGE.replace("VisionWorld", "Other"))
        self.assertIn("Made holds a private", self.refused())

    def test_an_address_of_a_private_network_is_refused(self):
        (self.app / "Made").write_text("join 10.20.30.40 now")
        self.assertIn("address of a private network", self.refused())


if __name__ == "__main__":
    unittest.main()
