"""Cloth that lies loosely on other cloth: lapels, and the edge around the hips. Each point
takes its weights from the skin right below, which is not how cloth moves."""
import numpy as np
from mathutils.bvhtree import BVHTree

from .hanging import smooth
from .hems import CLOSE, WIDE, open_edges, pieces, edges_of
from .parts import barycentric, normals_of

# A flap has other cloth of the same piece this close below it, in metres.
LEAST, MOST = 0.0015, 0.03
# The weights of the edge reach this far up.
UP = 0.12
# They fade out towards the front over this depth, as raised thighs push the cloth there.
FRONT = 0.16


def lying(points, weights, faces):
    """Gives a flap the weights of the cloth below it, so that its tip stays down."""
    normals = normals_of(points, faces)
    triangles = [(face[0][0], face[i][0], face[i + 1][0]) for face in faces for i in range(1, len(face) - 1)]
    piece_of = {point: number for number, piece in enumerate(pieces(edge for face in faces for edge in edges_of(face)))
                for point in piece}
    tree = BVHTree.FromPolygons(points.tolist(), triangles)
    below = {}
    for point in {corner[0] for face in faces for corner in face}:
        hit, normal, index, _ = tree.ray_cast(points[point] - normals[point] * LEAST, -normals[point], MOST)
        if hit is None or normal.dot(normals[point].tolist()) < 0.5:
            continue
        corners = list(triangles[index])
        if piece_of[corners[0]] == piece_of[point]:
            shares = np.clip(barycentric(np.array(hit), points[corners]), 0, 1)
            below[point] = shares @ weights[corners] / shares.sum()
    result = weights.copy()
    for point, row in below.items():
        result[point] = row
    return result


def even_weights(points, weights, faces, in_front=False):
    """Lets the edge of a shirt or a jacket follow both legs on a soft curve at the sides and
    behind, and `in_front` as well if nothing opens there. Otherwise it shows the gap between
    the legs of somebody who sits, and goes up in a sharp fold with each step."""
    result = weights.copy()
    for piece in pieces(edge for face in faces for edge in edges_of(face)):
        own = set(piece)
        lowest = points[piece, 1].min()
        # Both cuffs of trousers are no hem: one loop alone has to be as wide as the hips.
        hem = [point for loop in open_edges([face for face in faces if face[0][0] in own])
               if points[loop, 1].min() < lowest + CLOSE and np.ptp(points[loop, 0]) >= WIDE
               for point in loop if points[point, 1] < lowest + CLOSE]
        if not hem:
            continue
        around = np.arctan2(points[:, 0] - points[hem, 0].mean(), points[:, 2] - points[hem, 2].mean())
        waves = np.stack([np.ones(len(points)), np.cos(around), np.sin(around), np.cos(2 * around),
                          np.sin(2 * around)], 1)
        curve = np.linalg.lstsq(waves[hem], weights[hem], rcond=None)[0]
        wanted = np.clip(waves[piece] @ curve, 0, None)
        wanted /= wanted.sum(axis=1, keepdims=True)
        behind = smooth(0.5 - (points[piece, 2] - points[hem, 2].mean()) / FRONT)
        share = (smooth((lowest + UP - points[piece, 1]) / UP) * (1 if in_front else behind))[:, None]
        result[piece] = weights[piece] * (1 - share) + wanted * share
    return result
