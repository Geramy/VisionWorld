"""Suits come as one file: jacket, trousers, shirt. Takes away what one of its pieces hides
of another, so that it does not come through in motion. Runs inside Blender."""
from collections import Counter, defaultdict
from dataclasses import replace

import numpy as np
from mathutils.bvhtree import BVHTree

from .rims import TUCKED, UNDER_CLOTH, away_from

# Pieces with a smaller share of the faces, such as buttons and laces, stay as they are.
LARGE = 0.03
OVER = 0.03  # Cloth so far outside of a piece hides it.
# So many points of an inner piece may stick out so far. Other rays start just over a point.
FEW, PIERCES, JUST = 6, 0.008, 1e-4
DEEPER = 0.008  # What stays sinks by this much more until it ends.


def pieces_of(part):
    """For each face the number of the connected piece that it belongs to."""
    _, place = np.unique(part.points.round(5), axis=0, return_inverse=True)
    place = place.ravel()
    above = list(range(place.max() + 1))

    def root(index):
        while above[index] != index:
            above[index] = above[above[index]]
            index = above[index]
        return index

    for face in part.faces:
        first = root(place[face[0][0]])
        for corner, _ in face[1:]:
            above[root(place[corner])] = first
    return np.array([root(place[face[0][0]]) for face in part.faces])


def large_pieces(part):
    """`part` once for each of its large connected pieces, with the faces of that piece only."""
    piece = pieces_of(part)
    return [replace(part, faces=[face for face, own in zip(part.faces, piece) if own == number])
            for number, count in Counter(piece.tolist()).items() if count >= LARGE * len(piece)]


def rooms(part, faces, tree):
    """For each point of these faces the way out to cloth that lies over it, or infinity. A few
    points that stick out through the cloth, with hidden ones all around, count as hidden too."""
    def room(point, start):
        place, normal = part.points[point], part.normals[point]
        _, facing, _, away = tree.ray_cast(place + normal * start, normal, OVER - start)
        return away + start if away is not None and facing.dot(normal.tolist()) > 0.3 else np.inf

    beside = defaultdict(set)
    for face in faces:
        for corner in face:
            beside[corner].update(face)
    found = {point: room(point, JUST) for point in beside}
    waiting = {point for point, away in found.items() if not np.isfinite(away)}
    while waiting:
        group = around = {waiting.pop()}
        while around:
            around = set().union(*(beside[point] for point in around)) & waiting
            waiting -= around
            group = group | around
        if len(group) <= FEW:
            found.update({point: room(point, -PIERCES) for point in group})
    whole = np.full(len(part.points), np.inf)
    whole[list(found)] = list(found.values())
    return whole


def without_hidden(part):
    """`part` without what its own outer pieces hide."""
    pieces = large_pieces(part)
    if len(pieces) < 2:
        return part
    points, gone = part.points.copy(), np.zeros(len(part.points), bool)
    corners = [[[corner for corner, _ in face] for face in piece.faces] for piece in pieces]
    trees = [BVHTree.FromPolygons(part.points.tolist(), faces) for faces in corners]
    for number, faces in enumerate(corners):
        room = np.min([rooms(part, faces, tree) for tree in trees[:number] + trees[number + 1:]], axis=0)
        # A face that is seen in part keeps its shape.
        seen = np.unique([corner for face in faces if not all(np.isfinite(room[face])) for corner in face] or [-1])
        mine = np.setdiff1d(np.concatenate(faces), seen)
        behind = away_from(part.points[mine], part.points[seen])
        gone[mine] = behind > TUCKED
        sunk = UNDER_CLOTH + DEEPER * np.clip(behind / TUCKED, 0, 1)
        points[mine] -= part.normals[mine] * np.maximum(sunk - room[mine], 0)[:, None]
    faces = [face for face in part.faces if not all(gone[corner] for corner, _ in face)]
    return replace(part, points=points, faces=faces).without_unused()
