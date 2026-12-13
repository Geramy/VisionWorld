"""Clothes, hair, eyes and skins of MakeHuman, fitted to a figure."""
import json
import re
from dataclasses import dataclass, field
from pathlib import Path

import numpy as np

from .sources import read_obj


@dataclass
class Material:
    color: tuple = (1.0, 1.0, 1.0)
    color_file: Path = None
    normal_file: Path = None
    see_through: bool = False
    paint: tuple = None  # Replaces the color and keeps light and dark.
    contrast: float = 0.8  # Of light and dark then, where 1 is that of the picture.
    repeat: tuple = None  # of the pattern on a skirt that widens, see flared.py
    pixels: np.ndarray = None  # A picture that comes from no file.
    iris: tuple = None  # Darkens the colored part of an eye.
    areas: object = None  # Only of skin: see skin_tone.py.
    lids: float = 0.0  # Only of skin: how much closer to the cheeks their tone comes, up to 1.
    relief_full: bool = False  # Its normal picture holds stitches and is not halved.


@dataclass
class Fitted:
    """A mesh whose points hang on points of the base mesh."""
    faces: list
    uvs: np.ndarray
    references: np.ndarray  # For each point three points of the base mesh,
    shares: np.ndarray  # how much of each,
    offsets: np.ndarray  # and how far from there, before scaling.
    scales: list  # For x, y and z: two points of the base mesh and their usual distance.
    hidden: np.ndarray = field(default_factory=lambda: np.zeros(0, int))

    def place(self, points):
        factors = np.array([abs(points[a, axis] - points[b, axis]) / usual if usual else 1.0
                            for axis, (a, b, usual) in enumerate(self.scales)])
        return np.einsum("ij,ijk->ik", self.shares, points[self.references]) + self.offsets * factors

    def weights(self, weights):
        mixed = np.clip(np.einsum("ij,ijk->ik", self.shares, weights[self.references]), 0, None)
        return mixed / mixed.sum(axis=1, keepdims=True)


OTHER_LICENCES = re.compile(r"GPL|GNU|CC.BY", re.IGNORECASE)
TEXT_FILES = (".mhclo", ".mhmat", ".obj", ".mtl", ".txt", ".json")


def check_text(file, text):
    """The list of a pack may say CC0 while the file itself says something else."""
    if OTHER_LICENCES.search(text) and "released as CC0" not in text:
        raise ValueError(f"{file.name} names another licence than CC0")


def check_licence(folder):
    """Only what its maker gave away for any use."""
    entries = {}
    files = next(parent for parent in folder.parents if parent.name == "files")
    for file in (files / "packs").glob("*.json"):
        entries |= json.loads(file.read_text(encoding="utf-8"))
    # A few folders have a longer name than their entry.
    listed = [entry for name, entry in entries.items() if folder.name.startswith(name)]
    if not listed or any(entry.get("license") != "CC0" for entry in listed):
        raise ValueError(f"{folder.name} is not listed as CC0")
    for file in folder.iterdir():
        if file.suffix.lower() in TEXT_FILES:
            check_text(file, file.read_text(encoding="utf-8", errors="replace"))


def load_fitted(folder):
    check_licence(folder)
    file = next(folder.glob("*.mhclo"))
    lines = file.read_text(encoding="utf-8", errors="replace").splitlines()
    scales, rows, hidden, part, mesh = {}, [], [], "head", None
    for line in lines:
        words = line.split()
        if not words or words[0].startswith("#"):
            continue
        if words[0] == "verts":
            part = "points"
        elif words[0] == "delete_verts":
            part = "hidden"
        elif words[0] in ("weights", "material", "obj_file") or words[0][0].isalpha():
            if words[0] == "obj_file":
                mesh = folder / words[1]
            if words[0] in ("x_scale", "y_scale", "z_scale"):
                scales[words[0][0]] = (int(words[1]), int(words[2]), float(words[3]))
            if words[0] == "weights":
                part = "head"
        elif part == "points":
            rows.append([float(word) for word in words])
        elif part == "hidden":
            hidden += words
    references = np.array([[int(v) for v in (row[:3] if len(row) > 3 else [row[0]] * 3)] for row in rows])
    shares = np.array([row[3:6] if len(row) > 3 else [1, 0, 0] for row in rows], float)
    offsets = np.array([row[6:9] if len(row) > 8 else [0, 0, 0] for row in rows], float)
    points, groups, uvs = read_obj(mesh or next(folder.glob("*.obj")))
    assert len(points) == len(rows), folder
    faces = [face for group in groups.values() for face in group]
    return Fitted(faces, uvs, references, shares, offsets,
                  [scales.get(axis, (0, 0, 0)) for axis in "xyz"], numbers(hidden))


def numbers(words):
    """Reads lists such as 3 4 10 - 20."""
    found, index = [], 0
    while index < len(words):
        first = int(words[index])
        if index + 2 < len(words) and words[index + 1] == "-":
            found += range(first, int(words[index + 2]) + 1)
            index += 3
        else:
            found.append(first)
            index += 1
    return np.array(found, int)


def load_material(path):
    material = Material()
    if path.parent.name != "materials":  # Shared by all eyes, and not listed one by one.
        check_licence(path.parent)
    text = path.read_text(encoding="utf-8", errors="replace")
    check_text(path, text)
    for line in text.splitlines():
        words = line.split()
        if len(words) < 2:
            continue
        name, rest = words[0].lower(), line.split(None, 1)[1].strip()
        if name in ("diffusetexture", "normalmaptexture") and (path.parent / rest).exists():
            setattr(material, "color_file" if name[0] == "d" else "normal_file", path.parent / rest)
        elif name == "reliefsize":
            material.relief_full = rest.lower() == "full"
        elif name == "transparent":
            material.see_through = rest.lower() == "true"
        elif name == "diffusecolor":
            material.color = tuple(float(word) for word in words[1:4])
    if material.color_file:
        material.color = (1.0, 1.0, 1.0)
    return material
