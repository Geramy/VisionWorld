"""Puts all parts of one person together: a few levels, each with one list of points."""
import io
from dataclasses import dataclass, replace

import numpy as np
from PIL import Image

from packing.clear_pixels import with_color_everywhere
from packing.fine_skin import with_fine_color
from packing.mesh import CUT, SMALLEST_MOVE, SOFT, SOLID, Mesh, joined, round_normals, without_unused
from packing.skin_marks import as_tints, is_face

# How near the finest level is looked at, in metres. It decides how fine its pictures are.
NEAREST = 1.0
CLOTH, SKIN, HAIR, WET = range(4)  # As VWPersonSurfaceKind in PeopleShaderTypes.h.
# Faces are looked at from nearer than everything else, so they get a picture of their own.
FACE_NEAREST = 0.4
# Below this nothing is seen of a point of a see-through picture.
UNSEEN = 0.04
BLOCK = 8  # Pixels that count as one when looking for hairs.
# Strands of hair need finer pixels than cloth.
STRANDS = 3.0
# How far the brows of a coarse level may be from those of the finest, in metres.
BROWS_APART = 0.01


@dataclass
class Material:
    color: str = ""
    slope: str = ""
    rough: float = 1.0
    kind: int = 0
    piece: int = 0  # Counted from 1, and 0 for what comes in one color only.


def numbers(glb, index):
    found, width = glb.values(index)
    found = np.array(found)
    return found.reshape(-1, width) if width > 1 else found


class Reader:
    """`kinds` gives the number of a material by the start of its name."""

    def __init__(self, glb, definition, textures, kinds):
        self.glb, self.textures, self.kinds = glb, textures, kinds
        self.shapes = list(definition.shapes)
        levels = list(definition.levels())
        self.suffixes = [level["suffix"] for level in levels]
        # Levels with the same picture are looked at from as near as the first of them.
        self.nearest, ends = [], [NEAREST, *(level["up_to_metres"] for level in levels)]
        for level in levels:
            self.nearest.append(ends[[other["like"] for other in levels].index(level["like"])])
        # Where the pictures of coarse levels went.
        self.cuts = {}
        nodes, skin = glb.list("nodes"), glb.list("skins")[0]
        names = [nodes[joint]["name"] for joint in skin["joints"]]
        helpers = [helper["name"] for helper in definition["helpers"]]
        order = {name: number for number, name in enumerate([*definition.bones, *helpers])}
        if set(names) not in (set(definition.bones), set(order)):
            raise ValueError("The bones are not those of skeleton.json, with all helpers or none")
        self.bone_of_joint = np.array([order[name] for name in names])
        rest = np.linalg.inv(numbers(glb, skin["inverseBindMatrices"]).reshape(-1, 4, 4).transpose(0, 2, 1))
        self.places = np.zeros((len(names), 3))
        self.places[self.bone_of_joint] = rest[:, :3, 3]
        for helper, place in zip(definition["helpers"], self.places[len(definition.bones):]):
            sides = [self.places[order[side + helper["between"]]] for side in ("left", "right")]
            if np.abs(np.mean(sides, axis=0) - place).max() > 0.001:
                raise ValueError(f"{helper['name']} is not in the middle between the legs")
        self.materials = []
        # Each piece of clothing that comes in several colors, by the number of its material.
        dyes = [material.get("extras", {}).get("vwColors") for material in glb.list("materials")]
        self.piece_of = {number: 1 + i for i, number in enumerate(i for i, d in enumerate(dyes) if is_one_piece(d))}
        self.pieces = [dyes[number] for number in self.piece_of]
        self.brows = self._see_through_points()

    def _see_through_points(self):
        """Where the finest level has brows and lashes. The coarse levels are one mesh and do not say."""
        glb, found = self.glb, [np.empty((0, 3))]
        for node in glb.list("nodes"):
            if "mesh" in node and self._level_of(node["name"]) == 0:
                found += [numbers(glb, part["attributes"]["POSITION"])
                          for part in glb.list("meshes")[node["mesh"]]["primitives"]
                          if glb.list("materials")[part["material"]].get("alphaMode") == "BLEND"]
        return np.concatenate(found).astype(float)

    def _with_soft_brows(self, order, points):
        if not len(self.brows) or not len(order[CUT]):
            return order
        corners = points[order[CUT]]
        apart = np.linalg.norm(corners[:, :, None] - self.brows, axis=3).min(axis=2)
        is_brow = apart.max(axis=1) < BROWS_APART
        return [order[SOLID], order[CUT][~is_brow], np.concatenate([order[SOFT], order[CUT][is_brow]])]

    def level(self, number):
        meshes = [self._part(node, number) for node in self.glb.list("nodes")
                  if "mesh" in node and self._level_of(node["name"]) == number]
        return joined([part for parts in meshes for part in parts])

    def _level_of(self, name):
        return next(i for i in reversed(range(len(self.suffixes))) if name.endswith(self.suffixes[i]))

    def _part(self, node, number):
        mesh = self.glb.list("meshes")[node["mesh"]]
        names = mesh.get("extras", {}).get("targetNames", [])
        return [found for part in mesh["primitives"] for found in self._primitives(node["name"], part, names, number)]

    def _primitives(self, name, part, shape_names, level):
        """One mesh, or two for a head: the face and the rest."""
        corners = numbers(self.glb, part["indices"]).astype(int).reshape(-1, 3)
        if name != "Head":
            is_in_face = level == 0 and name in ("Brows", "Lashes")
            return [self._primitive(name, part, shape_names, level, corners, FACE_NEAREST if is_in_face else self.nearest[level])]
        face = is_face(numbers(self.glb, part["attributes"]["TEXCOORD_0"]).astype(float), corners)
        return [without_unused(self._primitive(name, part, shape_names, level, corners[chosen], away))
                for chosen, away in ((face, FACE_NEAREST), (~face, self.nearest[level])) if chosen.any()]

    def _primitive(self, name, part, shape_names, level, triangles, away):
        glb, at = self.glb, part["attributes"]
        points = numbers(glb, at["POSITION"]).astype(float)
        uvs = numbers(glb, at["TEXCOORD_0"]).astype(float)
        if uvs.min() < -0.01 or uvs.max() > 1.01:
            raise ValueError(f"{name}: the picture repeats, which the app cannot draw")
        uvs = uvs.clip(0, 1)
        tints = np.ones((len(points), 3))
        if "COLOR_0" in at:
            tints = numbers(glb, at["COLOR_0"])[:, :3].astype(float).clip(0, 1)
        record = glb.list("materials")[part["material"]]
        picture = self._picture(record)
        order = self._sorted(triangles, uvs, picture, record.get("alphaMode", "OPAQUE"), record.get("alphaCutoff", 0.5))
        if level > 0:
            order = self._with_soft_brows(order, points)
        tints = tints * record["pbrMetallicRoughness"].get("baseColorFactor", [1, 1, 1, 1])[:3]
        if level == 0 and name in ("Head", "Body"):
            tints = as_tints(uvs)
        uvs, material = self._material(name, record, points, uvs, triangles, away, level > 0)
        moves = {}
        for shape, target in zip(shape_names, part.get("targets", [])):
            offsets = numbers(glb, target["POSITION"]).astype(float)
            if np.abs(offsets).max() > SMALLEST_MOVE:
                moves[self.shapes.index(shape)] = offsets
        normals = numbers(glb, at["NORMAL"]).astype(float)
        if level == 0 and name == "Eyes":
            normals = round_normals(points)
        return Mesh(points, normals, uvs,
                    self.bone_of_joint[numbers(glb, at["JOINTS_0"]).astype(int)],
                    numbers(glb, at["WEIGHTS_0"]).astype(float), tints,
                    self._pieces(part, material, len(points)), order, moves)

    def _pieces(self, part, material, count):
        """The material of each point. A coarse level has one for all clothes, which is split here."""
        pieces = np.full(count, self.piece_of.get(part["material"], 0))
        if "_PIECE" in part["attributes"]:
            pieces = numbers(self.glb, part["attributes"]["_PIECE"]).astype(int)
            if pieces.max() > len(self.pieces):
                raise ValueError("A point belongs to a piece of clothing that does not exist")
        found = np.zeros(count, int)
        for piece in np.unique(pieces):
            found[pieces == piece] = self._number(replace(material, piece=int(piece)))
        return found

    def _number(self, material):
        if material not in self.materials:
            self.materials.append(material)
        return self.materials.index(material)

    def _bytes(self, texture):
        image = self.glb.list("images")[self.glb.list("textures")[texture["index"]]["source"]]
        return self.glb.view(image["bufferView"])[0]

    def _picture(self, record):
        texture = record["pbrMetallicRoughness"].get("baseColorTexture")
        if texture is None or record.get("alphaMode", "OPAQUE") == "OPAQUE":
            return None
        return np.asarray(Image.open(io.BytesIO(self._bytes(texture))).convert("RGBA"))[..., 3] / 255.0

    @staticmethod
    def _widest(alpha):
        """The most that is seen anywhere near, as single hairs fall between the places that are looked at."""
        high, wide = (side // BLOCK for side in alpha.shape)
        blocks = np.pad(alpha[:high * BLOCK, :wide * BLOCK].reshape(high, BLOCK, wide, BLOCK).max(axis=(1, 3)), 1)
        return np.max([np.roll(blocks, (y, x), axis=(0, 1)) for y in (-1, 0, 1) for x in (-1, 0, 1)], axis=0)[1:-1, 1:-1]

    @classmethod
    def _sorted(cls, triangles, uvs, alpha, mode, cutoff):
        """Only triangles with holes need the slow way, and fully clear ones none at all."""
        if alpha is None:
            return [triangles, triangles[:0], triangles[:0]]
        if mode == "BLEND":
            alpha = cls._widest(alpha)
        steps = np.array([(a, b, 8 - a - b) for a in range(9) for b in range(9 - a)]) / 8
        at = np.einsum("sk,tkd->tsd", steps, uvs[triangles])
        high, wide = alpha.shape
        seen = alpha[(at[..., 1] * high).astype(int).clip(0, high - 1), (at[..., 0] * wide).astype(int).clip(0, wide - 1)]
        clear, whole = seen.max(axis=1) < UNSEEN, seen.min(axis=1) > max(cutoff, 0.9)
        if mode == "BLEND":
            return [triangles[:0], triangles[:0], triangles[~clear]]
        return [triangles[whole], triangles[~whole & ~clear], triangles[:0]]

    def _material(self, name, record, points, uvs, triangles, away, is_coarse):
        surface = record["pbrMetallicRoughness"]
        used = uvs[np.unique(triangles)]
        low, high = (np.zeros(2), np.ones(2)) if is_coarse else (used.min(axis=0), used.max(axis=0))
        metres = metres_of_picture(points, uvs, triangles) / away
        found = Material(rough=surface.get("roughnessFactor", 1.0), kind=self.kinds(name))
        moved = uvs
        if "baseColorTexture" in surface:
            picture = self._bytes(surface["baseColorTexture"])
            see_through = record.get("alphaMode", "OPAQUE") != "OPAQUE"
            if see_through:
                picture = with_color_everywhere(picture)
            finish = None
            if name == "Head" and away == FACE_NEAREST:
                def finish(pixels, first, last):
                    return with_fine_color(pixels, first, last, metres * away)
            if picture in self.cuts:
                file, first, last = self.cuts[picture]
            else:
                file, first, last = self.textures.add(
                    picture, "color", low, high, metres * (STRANDS if found.kind == HAIR else 1), see_through, finish)
            if is_coarse:
                self.cuts[picture] = file, first, last
            found.color, moved = file.removesuffix(".ktx"), (uvs - first) / (last - first)
            if "normalTexture" in record:
                slope = self._bytes(record["normalTexture"])
                # One that is as large as the colors has patterns of its own, as of knitting.
                is_fine = Image.open(io.BytesIO(slope)).width >= Image.open(io.BytesIO(picture)).width
                # Cut the same way, so that both pictures share their uvs.
                file, *_ = self.textures.add(slope, "slope", low, high, metres * (1 if is_fine else 0.5), False)
                found.slope = file.removesuffix(".ktx")
        return moved.clip(0, 1), found


def is_one_piece(dyes):
    """Whether these are the colors of one piece, and not a list of them for each piece."""
    return bool(dyes) and not isinstance(dyes[0][0], list)


def metres_of_picture(points, uvs, triangles):
    """How long one whole picture would be on the person."""
    a, b = (points[triangles[:, side]] - points[triangles[:, 0]] for side in (1, 2))
    u, v = (uvs[triangles[:, side]] - uvs[triangles[:, 0]] for side in (1, 2))
    drawn = np.abs(u[:, 0] * v[:, 1] - u[:, 1] * v[:, 0])
    return np.sqrt(np.linalg.norm(np.cross(a, b), axis=1).sum() / max(drawn.sum(), 1e-9))
