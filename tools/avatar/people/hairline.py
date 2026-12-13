"""Lays the edge of short hair onto the head. Runs inside Blender."""
from dataclasses import replace

import numpy as np
from mathutils.bvhtree import BVHTree

from .lining import edges_of

# Hair whose edge lies closer to the head than this, for the most part, grows there
# everywhere. A fringe or a bob hangs free and stays as it is.
GROWS = 0.003
# The edge comes as near as this, in metres, and behind it the hair rises by no more than
# this share of the way. What one sees as the edge is where its picture ends, further in.
NEAR, STEEP = 0.0012, 0.35
# An edge further away than this belongs to a lock that stands out.
STANDS_OUT = 0.015


def laid_down(hair, head):
    """`hair` without gaps between its edge and the skin."""
    edges, _ = edges_of(hair)
    tree = BVHTree.FromPolygons(head.points.tolist(), [[corner[0] for corner in face] for face in head.faces])
    found = [tree.find_nearest(point) for point in hair.points]
    outwards = np.array([np.array(normal) for _, normal, _, _ in found])
    gaps = np.einsum("ij,ij->i", hair.points - np.array([np.array(hit) for hit, _, _, _ in found]), outwards)
    ends = np.array(sorted({end[0] for edge in edges for end in edge[:2]}), int)
    if not len(ends) or np.median(np.abs(gaps[ends])) > GROWS:
        return hair
    away = np.linalg.norm(hair.points[:, None] - hair.points[ends], axis=2)
    closest = away.argmin(axis=1)
    most = np.where(gaps[ends][closest] < STANDS_OUT, NEAR + STEEP * away.min(axis=1), np.inf)
    return replace(hair, points=hair.points - outwards * np.maximum(gaps - most, 0)[:, None])
