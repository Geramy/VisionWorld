"""The open edges of clothes, and what lies below and above them. Runs inside Blender."""
from collections import defaultdict

import numpy as np
from mathutils.bvhtree import BVHTree
from mathutils.kdtree import KDTree

from .parts import barycentric
from .thinning import triangles_of

# It looks this far for what is below, in metres.
REACH = 0.07
# Loops shorter than this are button holes and the like.
SHORTEST = 0.12
# An edge with another piece this close over it is not seen.
HIDDEN = 0.04
SUNK = 0.02  # So far the skin may lie over cloth that has sunk in.
AROUND = np.array([(1.0, 0, 0), (-1, 0, 0), (0, 0, 1), (0, 0, -1)])

UNDER_CLOTH = 0.010  # Two pieces that lie on each other never bend quite alike.
# How far cloth that is tucked into another piece reaches down in it, in metres.
TUCKED = 0.03


def away_from(points, others):
    """How far each point is from the nearest of the others."""
    if not len(others):
        return np.full(len(points), np.inf)
    tree = KDTree(len(others))
    for index, other in enumerate(others):
        tree.insert(other, index)
    tree.balance()
    return np.array([tree.find(point)[2] for point in points])


class Below:
    """The surfaces of the other parts, with all that their points carry."""

    def __init__(self, parts):
        self.surfaces = []
        for part in parts:
            faces = [[corner[0] for corner in face] for face in triangles_of(part.faces)]
            self.surfaces.append((part, faces, BVHTree.FromPolygons(part.points.tolist(), faces)))

    def under(self, place):
        """(part, corners, shares, normal, place) of the nearest surface that lies below a
        place. Skin may also lie a little over it: there the cloth has sunk in."""
        best, least = None, REACH
        for part, faces, tree in self.surfaces:
            hit, normal, index, away = tree.find_nearest(place, least)
            if hit is None:
                continue
            over = (place - np.array(hit)) @ np.array(normal)
            if over < (-SUNK if part.name in ("Head", "Body") else 0.0):
                continue
            best, least = (part, faces[index], np.array(normal), np.array(hit)), away
        if best is None:
            return None
        part, corners, normal, hit = best
        shares = np.clip(barycentric(hit, part.points[corners]), 0, 1)
        return part, corners, shares / shares.sum(), normal, hit

    def hides(self, place, outwards):
        """Whether one of these surfaces lies over a place, or all around it."""
        def hit(way):
            return any(tree.ray_cast(place + way * 0.001, way, HIDDEN)[0] is not None for _, _, tree in self.surfaces)

        return hit(outwards) or all(any(tree.ray_cast(place, way)[0] is not None for _, _, tree in self.surfaces)
                                    for way in AROUND)


def edges_of(part):
    """(point, uv) of both ends of each open edge as the face has them, and its face."""
    _, place = np.unique(part.points.round(5), axis=0, return_inverse=True)
    place, found = place.ravel(), defaultdict(list)
    for face in part.faces:
        for a, b in zip(face, face[1:] + face[:1]):
            if place[a[0]] != place[b[0]]:
                found[frozenset((place[a[0]], place[b[0]]))].append((a, b, face))
    open_ones = [same[0] for same in found.values() if len(same) == 1]
    beside = defaultdict(list)
    for edge in open_ones:
        for end in edge[:2]:
            beside[place[end[0]]].append(edge)
    kept, seen = [], set()
    for start in list(beside):
        loop, waiting = {}, [start]
        while waiting:
            at = waiting.pop()
            if at in seen:
                continue
            seen.add(at)
            for edge in beside[at]:
                loop[id(edge)] = edge
                waiting += [place[end[0]] for end in edge[:2]]
        if sum(np.linalg.norm(part.points[a[0]] - part.points[b[0]]) for a, b, _ in loop.values()) > SHORTEST:
            kept += loop.values()
    return kept, place
