"""Keeps the linings of clothes inside them at the ends of all sliders. A lining is flat where
the cloth over it bends, and its inner end goes along with the skin below, so both would come
apart on a much heavier or thinner body. Runs inside Blender."""
from dataclasses import replace

import numpy as np
from mathutils.bvhtree import BVHTree

from .parts import barycentric
from .rims import REACH, moves_alike, nearest_alike
from .thinning import triangles_of

LARGE = 0.01  # Metres. Sliders that move the cloth less change nothing here.
INSIDE = 0.002  # What was inside stays at least so deep.
MOST, TIMES = 0.025, 5  # The way inwards, and how often to look again.
BESIDE = 0.8  # The way to the cloth is as straight as this cosine, or it ends there.
SPOTS = np.array([(1, 1, 1), (4, 1, 1), (1, 4, 1), (1, 1, 4), (1, 1, 0), (0, 1, 1), (1, 0, 1)], float)
SPOTS /= SPOTS.sum(axis=1, keepdims=True)


def normals_of(corners):
    ways = np.cross(corners[:, 1] - corners[:, 0], corners[:, 2] - corners[:, 0])
    return ways / np.maximum(np.linalg.norm(ways, axis=1, keepdims=True), 1e-12)


class Over:
    """The places of the cloth that lie over some spots of a lining, wherever sliders move them."""

    def __init__(self, part, cloth, spots, weights):
        points, found = part.points, []
        tree = BVHTree.FromPolygons(points.tolist(), cloth.tolist())
        for number, spot in enumerate(spots):
            place, normal, face, away = nearest_alike(tree, part, cloth, spot, REACH, weights[number])
            if place is not None and (np.array(place) - spot) @ np.array(normal) >= BESIDE * away:
                shares = np.clip(barycentric(np.array(place), points[cloth[face]]), 0, 1)
                if moves_alike(part, cloth[face], shares / shares.sum(), weights[number]):
                    found.append((number, cloth[face], shares / shares.sum()))
        self.spots = np.array([number for number, _, _ in found], int)
        self.corners = np.array([corners for _, corners, _ in found], int).reshape(-1, 3)
        self.shares = np.array([shares for _, _, shares in found]).reshape(-1, 3)
        self.deep = self.outside(points, spots)[0]

    def outside(self, points, spots):
        """How far each spot is outside the cloth that was over it, and which way is out."""
        corners = points[self.corners]
        ways = normals_of(corners)
        return np.einsum("ij,ij->i", spots[self.spots] - np.einsum("ic,icx->ix", self.shares, corners), ways), ways


def staying_inside(part, first):
    """`part` with slides that keep its lining inside. The lining has the points from `first` on."""
    corners = np.array([[corner[0] for corner in triangle] for triangle in triangles_of(part.faces)])
    is_new = (corners >= first).any(axis=1)
    cloth, lining = corners[~is_new], corners[is_new]
    if not len(lining):
        return part

    def spots_of(values):
        return np.einsum("sc,fcx->fsx", SPOTS, values[lining]).reshape(-1, values.shape[1])

    over = Over(part, cloth, spots_of(part.points), spots_of(part.weights))
    slides = {name: offsets.copy() for name, offsets in part.slides.items()}
    for name, offsets in slides.items():
        if np.linalg.norm(offsets, axis=1).max() < LARGE:
            continue
        for _ in range(TIMES):
            now, ways = over.outside(part.points + offsets, spots_of(part.points + offsets))
            push = np.zeros_like(offsets)
            for index in np.nonzero((now > -INSIDE) & (now > over.deep + 1e-4))[0]:
                much = now[index] + INSIDE
                for corner in lining[over.spots[index] // len(SPOTS)]:
                    if corner >= first and much > np.linalg.norm(push[corner]):
                        push[corner] = ways[index] * much
            if not push.any():
                break
            moved = offsets - push - part.slides[name]
            far = np.linalg.norm(moved, axis=1, keepdims=True)
            offsets[:] = part.slides[name] + moved * np.minimum(1, MOST / np.maximum(far, 1e-9))
    return replace(part, slides=slides)
