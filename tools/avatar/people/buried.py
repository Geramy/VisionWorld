"""Takes away the buttons, loops and cords of a piece that another piece lies over. They
would stand out through it. Runs inside Blender."""
from dataclasses import replace

import numpy as np

from .sewn_on import SMALL, islands

CLOSE = 0.03  # So far from the cloth over it,
BESIDE = 0.8  # and not beyond its edge: the way to it is as straight as this cosine.
SHARE = 0.3  # Of its points that have to lie there.
FLAT = 0.05  # They are no thicker than this, in metres. A sock goes around the ankle, and stays.


def lies_under(tree, point):
    """Whether the cloth goes on over a point, or so close below it that it belongs there."""
    hit, normal, _, away = tree.find_nearest(point.tolist(), CLOSE)
    return hit is not None and abs((point - np.array(hit)) @ np.array(normal)) >= BESIDE * away


def without_buried(piece, tree):
    """`tree` has the faces of all that is worn over the piece."""
    group, gone = islands(piece.points, piece.faces), set()
    for island in np.unique(group):
        points = piece.points[group == island]
        size = np.ptp(points, axis=0)
        if size.max() < SMALL and size.min() < FLAT and np.mean([lies_under(tree, point) for point in points]) > SHARE:
            gone.add(island)
    if not gone:
        return piece
    faces = [face for face in piece.faces if group[face[0][0]] not in gone]
    return replace(piece, faces=faces).without_unused()
