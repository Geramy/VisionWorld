"""Takes away the skin that clothes cover, and pulls in what would poke through them.
Runs inside Blender."""
import numpy as np
from mathutils.bvhtree import BVHTree

from .parts import barycentric

# Clothes this close over the skin cover it, and skin this far outside them pokes through.
OVER, THROUGH = 0.045, 0.03
BELOW = 0.004
# Skirts hang this far from the legs. Legs under them would come through at every step.
SKIRT = 0.35
# Hair further from the head than this hangs, and does not grow there.
CLOSE_HAIR = 0.014
# Rings of points that stay under the edge of the clothes.
MARGIN = 2


def tree_of(parts):
    points, faces, first = [], [], 0
    for part in parts:
        points += part.points.tolist()
        faces += [[first + corner[0] for corner in face] for face in part.faces]
        first += len(part.points)
    return BVHTree.FromPolygons(points, faces) if faces else None


def neighbours_of(count, faces):
    """Pairs of points that share an edge."""
    pairs = {(face[i][0], face[(i + 1) % len(face)][0]) for face in faces for i in range(len(face))}
    return np.array([pair for a, b in pairs for pair in ((a, b), (b, a))])


def cover(skin, clothes, over=OVER, legs=(), below=BELOW, margin=MARGIN, kept=()):
    """Returns the skin without its covered faces."""
    tree = tree_of(clothes)
    if not tree:
        return skin
    covered, depth = np.zeros(len(skin.points), bool), np.zeros(len(skin.points))
    wide = skin.weights[:, legs].sum(axis=1) > 0.5 if len(legs) else np.zeros(len(skin.points), bool)
    for index, (point, normal) in enumerate(zip(skin.points, skin.normals)):
        _, _, _, away = tree.ray_cast(point + normal * 1e-4, normal, SKIRT if wide[index] else over)
        _, cloth_normal, _, inside = tree.ray_cast(point, -normal, THROUGH)
        if inside is not None and cloth_normal.dot(normal.tolist()) > 0.3 and (away is None or inside < away):
            covered[index], depth[index] = True, inside + below
        elif away is not None:
            covered[index], depth[index] = True, max(below - away, 0)
    if skin.numbers is not None and len(kept):
        # The ring at the neck must meet the head.
        ring = np.isin(skin.numbers, kept)
        covered[ring], depth[ring] = False, 0
    gone = covered.copy()
    pairs = neighbours_of(len(skin.points), skin.faces)
    for _ in range(margin):
        edge = np.zeros(len(gone), bool)
        edge[pairs[~gone[pairs[:, 1]], 0]] = True
        gone &= ~edge
    skin.points = skin.points - skin.normals * depth[:, None]
    skin.faces = [face for face in skin.faces if not all(gone[point] for point, _ in face)]
    return skin.without_unused()


def layer(parts, ring, legs):
    """Covers the skin with the clothes, and each piece with those named before it."""
    clothes = [part for part in parts if part.name.startswith("Clothes")]
    layers, outer = [], []
    for piece in clothes:
        outer.append(cover(piece, outer))
    layers += outer
    return [cover(part, layers, legs=legs, kept=ring) if part.name == "Body" else part
            for part in parts if part not in clothes] + layers


def hair_over(skin, hair, solid, cheeks):
    """How much hair lies close over each point of the skin, from 0 to 1, fading at the
    edge. Hair hangs over the `cheeks` but does not grow there. `solid` tells whether the picture of the hair is solid at a (u, v)."""
    triangles = [(face[0], face[i], face[i + 1]) for face in hair.faces for i in range(1, len(face) - 1)]
    tree = BVHTree.FromPolygons(hair.points.tolist(), [[corner[0] for corner in t] for t in triangles])

    def covered(point, normal):
        start, left = point, CLOSE_HAIR
        for _ in range(8):
            hit, _, index, away = tree.ray_cast(start + normal * 1e-4, normal, left)
            if hit is None:
                return False
            corners = triangles[index]
            shares = barycentric(np.array(hit), hair.points[[corner[0] for corner in corners]])
            if solid(shares @ hair.uvs[[corner[1] for corner in corners]]):
                return True
            start, left = np.array(hit), left - away - 1e-4
            if left <= 0:
                return False
        return False

    amount = np.array([covered(*pair) for pair in zip(skin.points, skin.normals)], float)
    amount[cheeks] = 0
    pairs = neighbours_of(len(skin.points), skin.faces)
    count = np.bincount(pairs[:, 0], minlength=len(amount))
    return (amount + np.bincount(pairs[:, 0], amount[pairs[:, 1]], len(amount)) / count) / 2
