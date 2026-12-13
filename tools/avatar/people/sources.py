"""Where the downloaded files of MakeHuman lie. See docs/avatar/Sources.md."""
import gzip
from pathlib import Path

import numpy as np


class Sources:
    def __init__(self, folder):
        """`folder` has mpfb/ with the add-on's source and packs/ with the unpacked packs."""
        self.folder = Path(folder)
        self.data = next(self.folder.glob("mpfb/**/src/mpfb/data"))
        self.packs = self.folder / "packs"

    def target(self, name):
        """A form as (points, offsets in decimetres), such as "nose/nose-hump-incr"."""
        for path in (self.data / "targets" / f"{name}.target.gz",
                     self.packs / "faceunits01/files/targets" / f"{name}.target"):
            if path.exists():
                return read_target(path)
        raise FileNotFoundError(name)

    def sides(self, name):
        """Both names of a form that each side has for itself: "eyes/*-eye-scale-incr" stands for two."""
        return [name.replace("*", side) for side in "lr"] if "*" in name else [name]

    def has_target(self, name):
        return (self.data / "targets" / f"{name}.target.gz").exists()

    def asset(self, kind, name):
        """The folder of a piece of clothing, hair, skin and so on."""
        found = sorted(self.packs.glob(f"*/files/{kind}/{name}"))
        if not found:
            raise FileNotFoundError(f"{kind}/{name}")
        return found[0]


def read_target(path):
    opened = gzip.open(path, "rt", encoding="utf-8") if path.suffix == ".gz" else path.open(encoding="utf-8")
    with opened as file:
        rows = [line.split() for line in file if line.strip() and not line.startswith(("#", '"'))]
    points = np.array([int(row[0]) for row in rows], int)
    return points, np.array([[float(value) for value in row[1:4]] for row in rows]).reshape(-1, 3)


def read_obj(path):
    """Points, then for each group its faces as [(point, uv), ...], and the uvs."""
    points, uvs, groups, group = [], [], {}, "all"
    for line in path.read_text(encoding="utf-8", errors="replace").splitlines():
        words = line.split()
        if not words:
            continue
        if words[0] == "v":
            points.append([float(word) for word in words[1:4]])
        elif words[0] == "vt":
            uvs.append([float(word) for word in words[1:3]])
        elif words[0] == "g":
            group = words[1] if len(words) > 1 else "all"
        elif words[0] == "f":
            corners = [word.split("/") for word in words[1:]]
            groups.setdefault(group, []).append(
                [(int(c[0]) - 1, int(c[1]) - 1 if len(c) > 1 and c[1] else 0) for c in corners])
    return np.array(points), groups, np.array(uvs).reshape(-1, 2)
