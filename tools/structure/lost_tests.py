#!/usr/bin/env python3
"""Finds tests that a commit took out without saying so. A test that is gone cannot fail.

Usage: lost_tests.py [<range of commits>]    without one, the last commit

A test that only moved to another suite is not lost. A commit that takes one out on
purpose has the name of the test in its message.
"""

import re
import subprocess
import sys
from collections import Counter

PATTERNS = (re.compile(r"^\s*TEST(?:_F|_P)?\(\s*\w+\s*,\s*(\w+)\s*\)", re.MULTILINE),
            re.compile(r"^\s*def (test_\w+)\(", re.MULTILINE))


class LostTests:
    def __init__(self, repository="."):
        self.repository = repository

    def in_range(self, commits):
        """The names of the lost tests by commit."""
        lost = {}
        listed = self._git("rev-list", "--reverse", "--no-merges", "--parents", commits)
        for line in listed.splitlines():
            commit, *parents = line.split()
            if parents and (names := self._lost_in(commit, parents[0])):
                lost[commit] = names
        return lost

    def _lost_in(self, commit, parent):
        gone = self._tests_at(parent) - self._tests_at(commit)
        if not gone:
            return []
        message = self._git("log", "-1", "--format=%B", commit)
        return sorted(name for name in gone if not re.search(rf"\b{name}\b", message))

    def _tests_at(self, commit):
        found = subprocess.run(
            ["git", "-C", self.repository, "grep", "-h", "-A1", "-E", "TEST(_F|_P)?\\(|def test_", commit,
             "--", "*.cpp", "*.mm", "*.py"],
            capture_output=True, text=True, check=False)
        if found.returncode > 1:
            raise RuntimeError(found.stderr)
        return Counter(name for pattern in PATTERNS for name in pattern.findall(found.stdout))

    def _git(self, *arguments):
        return subprocess.run(["git", "-C", self.repository, *arguments], capture_output=True,
                              text=True, check=True).stdout


def main():
    lost = LostTests().in_range(sys.argv[1] if len(sys.argv) > 1 else "HEAD~1..HEAD")
    for commit, names in lost.items():
        print(f"{commit[:7]} takes out, without saying so: {', '.join(names)}")
    return 1 if lost else 0


if __name__ == "__main__":
    sys.exit(main())
