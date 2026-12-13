"""Points and triangles of a part of a person, and how parts are put together."""
from dataclasses import dataclass, field

import numpy as np

SOLID, CUT, SOFT = range(3)
SMALLEST_MOVE = 0.0001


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


# What a Mesh has for each point, apart from the moves.
COLUMNS = ("points", "normals", "uvs", "bones", "weights", "tints", "materials")


def round_normals(points):
    """Normals of two balls, one on each side. The mesh of an eye is hollow in front of the
    iris, but what is seen to shine is the round and clear front over it."""
    normals = np.empty_like(points)
    for side in (points[:, 0] > 0, points[:, 0] <= 0):
        ball = points[side]
        middle = np.linalg.lstsq(np.column_stack([2 * ball, np.ones(len(ball))]), (ball ** 2).sum(axis=1), rcond=None)[0][:3]
        away = ball - middle
        normals[side] = away / np.linalg.norm(away, axis=1, keepdims=True)
    return normals


def without_unused(mesh):
    """The same mesh without the points that none of its triangles has."""
    used = np.unique(np.concatenate([triangles.ravel() for triangles in mesh.triangles]))
    place = np.full(len(mesh.points), -1)
    place[used] = np.arange(len(used))
    return Mesh(**{column: getattr(mesh, column)[used] for column in COLUMNS},
                triangles=[place[triangles] for triangles in mesh.triangles],
                moves={shape: offsets[used] for shape, offsets in mesh.moves.items()})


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
