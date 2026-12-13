"""The colors that suit each piece of clothing, for people who share a model."""
import json
from pathlib import Path

import numpy as np

from glb import Glb, pack

# A list of (r, g, b) in a material. The app multiplies what it draws with the one that it
# chooses for a player; the first is the piece as it is.
NAME = "vwColors"
# For each point of a simple version which of the materials with NAME it belongs to, from 1.
PIECE = "_PIECE"
FILE = Path(__file__).with_name("colors.json")
MOST = 4.0  # More light than this the app does not add.
SAME = 0.12
UNSIGNED_BYTE = 5121


def suiting(piece, usual):
    """`usual` is the color of its picture. In colors.json "paints" are how cloth should
    look, as in a picture, and "tints" are what to multiply with, as light."""
    sets = json.loads(FILE.read_text(encoding="utf-8")).get(piece, {})
    found = [np.ones(3), *np.array(sets.get("tints", np.empty((0, 3))), float)]
    for paint in np.array(sets.get("paints", np.empty((0, 3))), float):
        tint = (paint / np.maximum(usual, 0.01)) ** 2.2
        if tint.max() <= MOST and np.abs(paint - usual).max() > SAME * max(usual):
            found.append(tint)
    return [[round(float(part), 3) for part in color] for color in found] if len(found) > 1 else []


def pieces(wishes):
    """What each part is called in MakeHuman's files."""
    named = {f"Clothes{number}": piece for number, piece in enumerate(wishes["clothes"])}
    return named | {part: wishes[part.lower()] for part in ("Hat", "Glasses", "Sandals") if part.lower() in wishes}


def number_pieces(path, names):
    """In a saved file, turns numbers from `names` into those that PIECE stands for, and
    floats, the only ones that Blender writes, into bytes."""
    glb = Glb(path.read_bytes())
    colorful = [record["name"] for record in glb.list("materials") if NAME in record.get("extras", {})]
    binary = bytearray(glb.binary)
    for mesh in glb.list("meshes"):
        for part in mesh["primitives"]:
            if PIECE not in part["attributes"]:
                continue
            accessor = glb.list("accessors")[part["attributes"][PIECE]]
            view = glb.list("bufferViews")[accessor["bufferView"]]
            found = np.array(glb.values(part["attributes"][PIECE])[0]).astype(int)
            numbers = np.array([0] + [colorful.index(name) + 1 if name in colorful else 0 for name in names])[found]
            start = view.get("byteOffset", 0) + accessor.get("byteOffset", 0)
            # Four bytes for each point, as before, with the number in the first one.
            binary[start:start + 4 * len(numbers)] = numbers.astype("<u4").tobytes()
            accessor["componentType"], view["byteStride"] = UNSIGNED_BYTE, 4
    path.write_bytes(pack(glb.json, bytes(binary)))
