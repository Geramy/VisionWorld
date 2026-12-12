"""Puts all parts of one person together: a few levels, each with one list of points."""
import io
from dataclasses import dataclass, field, replace

import numpy as np
from PIL import Image

LEVELS = ("", "_LOD1", "_LOD2", "_LOD3")
# How near each level is looked at, in metres. It decides how fine its pictures are.
NEAREST = (1.0, 4.0, 12.0, 40.0)
SOLID, CUT, SOFT = range(3)
CLOTH, SKIN, HAIR, WET = range(4)  # As VWPersonSurfaceKind in PeopleShaderTypes.h.
# Below this nothing is seen of a point of a see-through picture.
UNSEEN = 0.04
SMALLEST_MOVE = 0.0001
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


@dataclass
class Mesh:
    points: np.ndarray
    normals: np.ndarray
    uvs: np.ndarray
    bones: np.ndarray
    weights: np.ndarray
    tints: np.ndarray
    materials: np.ndarray
    triangles: list  # for SOLID, CUT and SOFT
    moves: dict = field(default_factory=dict)  # face shape -> offsets of all points
    shade: np.ndarray = None


def numbers(glb, index):
    found, width = glb.values(index)
    found = np.array(found)
    return found.reshape(-1, width) if width > 1 else found


# What a Mesh has for each point, apart from the moves.
COLUMNS = ("points", "normals", "uvs", "bones", "weights", "tints", "materials")


class Reader:
    """`kinds` gives the number of a material by the start of its name."""

    def __init__(self, glb, definition, textures, kinds):
        self.glb, self.textures, self.kinds = glb, textures, kinds
        self.shapes = list(definition.shapes)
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

    @staticmethod
    def _level_of(name):
        return next(i for i in reversed(range(len(LEVELS))) if name.endswith(LEVELS[i]))

    def _part(self, node, number):
        mesh = self.glb.list("meshes")[node["mesh"]]
        names = mesh.get("extras", {}).get("targetNames", [])
        return [self._primitive(node["name"], part, names, number) for part in mesh["primitives"]]

    def _primitive(self, name, part, shape_names, level):
        glb, at = self.glb, part["attributes"]
        points = numbers(glb, at["POSITION"]).astype(float)
        triangles = numbers(glb, part["indices"]).astype(int).reshape(-1, 3)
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
        uvs, material = self._material(name, record, points, uvs, triangles, NEAREST[level])
        tints = tints * record["pbrMetallicRoughness"].get("baseColorFactor", [1, 1, 1, 1])[:3]
        moves = {}
        for shape, target in zip(shape_names, part.get("targets", [])):
            offsets = numbers(glb, target["POSITION"]).astype(float)
            if np.abs(offsets).max() > SMALLEST_MOVE:
                moves[self.shapes.index(shape)] = offsets
        return Mesh(points, numbers(glb, at["NORMAL"]).astype(float), uvs,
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
    def _sorted(triangles, uvs, alpha, mode, cutoff):
        """Only triangles with holes need the slow way, and fully clear ones none at all."""
        if alpha is None:
            return [triangles, triangles[:0], triangles[:0]]
        steps = np.array([(a, b, 8 - a - b) for a in range(9) for b in range(9 - a)]) / 8
        at = np.einsum("sk,tkd->tsd", steps, uvs[triangles])
        high, wide = alpha.shape
        seen = alpha[(at[..., 1] * high).astype(int).clip(0, high - 1), (at[..., 0] * wide).astype(int).clip(0, wide - 1)]
        clear, whole = seen.max(axis=1) < UNSEEN, seen.min(axis=1) > max(cutoff, 0.9)
        if mode == "BLEND":
            return [triangles[:0], triangles[:0], triangles[~clear]]
        return [triangles[whole], triangles[~whole & ~clear], triangles[:0]]

    def _material(self, name, record, points, uvs, triangles, away):
        surface = record["pbrMetallicRoughness"]
        low, high = uvs.min(axis=0), uvs.max(axis=0)
        metres = metres_of_picture(points, uvs, triangles) / away
        found = Material(rough=surface.get("roughnessFactor", 1.0), kind=self.kinds(name))
        moved = uvs
        if "baseColorTexture" in surface:
            picture = self._bytes(surface["baseColorTexture"])
            see_through = record.get("alphaMode", "OPAQUE") != "OPAQUE"
            if see_through:
                picture = with_color_everywhere(picture)
            file, first, last = self.textures.add(picture, "color", low, high,
                                                  metres * (STRANDS if found.kind == HAIR else 1), see_through)
            found.color, moved = file.removesuffix(".ktx"), (uvs - first) / (last - first)
            if "normalTexture" in record:
                # Cut the same way, so that both pictures share their uvs.
                file, *_ = self.textures.add(self._bytes(record["normalTexture"]), "slope", low, high,
                                             metres * 0.5, False)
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


def with_color_everywhere(data):
    """Gives clear pixels the color of what is near them. Otherwise theirs, which is often
    black, gets into the edges as soon as the picture is made smaller."""
    picture = np.asarray(Image.open(io.BytesIO(data)).convert("RGBA"), np.float32) / 255
    steps = [np.dstack([picture[..., :3] * picture[..., 3:], picture[..., 3:]])]
    while min(steps[-1].shape[:2]) > 1:
        fine = steps[-1]
        steps.append((fine[::2, ::2] + fine[1::2, ::2] + fine[::2, 1::2] + fine[1::2, 1::2]) / 4)
    color = steps[-1][..., :3] / np.maximum(steps[-1][..., 3:], 1e-6)
    for fine in reversed(steps[:-1]):
        wide = color.repeat(2, axis=0).repeat(2, axis=1)
        share = np.minimum(fine[..., 3:] * 4, 1)
        color = fine[..., :3] / np.maximum(fine[..., 3:], 1e-6) * share + wide * (1 - share)
    filled = np.dstack([color, picture[..., 3:]]).clip(0, 1) * 255 + 0.5
    file = io.BytesIO()
    Image.fromarray(filled.astype(np.uint8), "RGBA").save(file, "PNG")
    return file.getvalue()


def with_moved_first(mesh):
    """The same mesh, but the points that a shape moves come first, as only those look for
    their moves when they are drawn."""
    if not mesh.moves:
        return mesh
    moved = np.any([np.abs(offsets).max(axis=1) > SMALLEST_MOVE for offsets in mesh.moves.values()], axis=0)
    order = np.argsort(~moved, kind="stable")
    place = np.empty_like(order)
    place[order] = np.arange(len(order))
    return Mesh(**{column: getattr(mesh, column)[order] for column in COLUMNS},
                triangles=[place[triangles] for triangles in mesh.triangles],
                moves={shape: offsets[order] for shape, offsets in mesh.moves.items()})


def joined(parts):
    """One mesh."""
    firsts = np.cumsum([0] + [len(part.points) for part in parts])
    shapes = sorted({shape for part in parts for shape in part.moves})
    moves = {shape: np.vstack([part.moves.get(shape, np.zeros_like(part.points)) for part in parts])
             for shape in shapes}
    together = {column: np.concatenate([getattr(part, column) for part in parts]) for column in COLUMNS}
    triangles = [np.vstack([part.triangles[kind] + first for part, first in zip(parts, firsts)])
                 for kind in (SOLID, CUT, SOFT)]
    return Mesh(**together, triangles=triangles, moves=moves)
