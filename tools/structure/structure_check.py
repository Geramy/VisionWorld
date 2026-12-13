#!/usr/bin/env python3
"""Keeps the source tree organised. The rules are described in docs/CodeStyle.md."""

import re
import sys
from pathlib import Path

MAX_LINES = 250
SOURCE_SUFFIXES = {".hpp", ".cpp", ".h", ".mm", ".m", ".swift", ".metal"}
PACKET_NAME = re.compile(r"^VW\w+Packet(Test)?$")
# What comes from the place of the head in the world. Things in the view must not know it.
WORLD_PLACE = re.compile(r"world_from_|projection_from_world|\bVWSceneUniforms\b|\bVWBufferIndexScene\b")
INCLUDE = re.compile(r'^\s*#\s*include\s+["<](VW[^">]+)[">]')
# What these projects may know of the others. Games bring their own rules to the physics.
MAY_KNOW = {"VWPhysics": ("VWPhysics/", "VWShared/Globe/")}
CLASS_DEFINITION = re.compile(r"^class\s+(?:\[\[\w+\]\]\s+)?(\w+)[^;]*$")


class StructureCheck:
    def __init__(self, root):
        self.root = Path(root)
        self.problems = []

    def run(self):
        for project in sorted((self.root / "projects").iterdir()):
            if project.is_dir():
                self._check_project(project)
                self._check_migrations(project)
        return self.problems

    def _check_project(self, project):
        for path in sorted(project.rglob("*")):
            if path.suffix not in SOURCE_SUFFIXES or not path.is_file():
                continue
            lines = path.read_text(encoding="utf-8").splitlines()
            self._check_length(path, lines)
            if not path.stem.isidentifier():
                self._report(path, "needs a plain file name")
            area = path.relative_to(project).parts
            self._check_packet_category(path, area)
            self._check_view(path, area, lines)
            self._check_independence(project, path, lines)
            if area[0] == "include":
                self._check_header(project, path, area, lines)
            elif area[0] in ("src", "tests"):
                self._check_source(path, area)
            else:
                self._report(path, "belongs under include/, src/ or tests/")

    def _check_migrations(self, project):
        """Two branches easily take the same number, and then no server can update its tables."""
        for number, path in enumerate(sorted(project.glob("migrations/*.sql")), start=1):
            if not path.name.startswith(f"{number:04}_"):
                self._report(path, f"must have the number {number:04}, each one once and none left out")
                return

    def _check_length(self, path, lines):
        if len(lines) > MAX_LINES:
            self._report(path, f"has {len(lines)} lines, the limit is {MAX_LINES}")

    def _check_header(self, project, path, area, lines):
        if len(area) < 4 or area[1] != project.name:
            self._report(path, f"must be include/{project.name}/<Subject>/<Name>")
        classes = [m.group(1) for m in map(CLASS_DEFINITION.match, lines) if m]
        if len(classes) > 1:
            self._report(path, f"defines several classes: {', '.join(classes)}")
        if len(classes) == 1 and classes[0] != path.stem:
            self._report(path, f"must be named after its class, {classes[0]}")

    def _check_packet_category(self, path, area):
        if not PACKET_NAME.match(path.stem):
            return
        folders = area[:-1]
        if len(folders) < 2 or folders[-2] != "Packets" or folders[-1] == "Core":
            self._report(path, "a packet must be in Packets/<Category>/")

    def _check_view(self, path, area, lines):
        """Holds for the Hud folders and for every shader that draws flat things."""
        is_flat = any("Hud/FlatSpace.h>" in line for line in lines) and path.suffix == ".metal"
        if "Hud" not in area and not is_flat:
            return
        for number, line in enumerate(lines, start=1):
            if WORLD_PLACE.search(line):
                self._report(path, f"line {number}: what hangs in the view must not follow the head in the world")

    def _check_independence(self, project, path, lines):
        allowed = MAY_KNOW.get(project.name)
        if allowed is None:
            return
        for number, line in enumerate(lines, start=1):
            include = INCLUDE.match(line)
            if include and not include.group(1).startswith(allowed):
                self._report(path, f"line {number}: {project.name} must not know {include.group(1)}")

    def _check_source(self, path, area):
        if len(area) < 3 and path.stem != "main":
            self._report(path, f"must be {area[0]}/<Subject>/<Name>")

    def _report(self, path, problem):
        self.problems.append(f"{path.relative_to(self.root)}: {problem}")


def main():
    problems = StructureCheck(sys.argv[1]).run()
    for problem in problems:
        print(problem)
    return 1 if problems else 0


if __name__ == "__main__":
    sys.exit(main())
