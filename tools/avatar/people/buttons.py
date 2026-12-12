"""Round buttons in place of the square blocks that some shirts have."""
import numpy as np

from .hems import edges_of, pieces

# In metres, and corners of the round edge.
LARGEST_BLOCK, RADIUS, DOME, CORNERS = 0.03, 0.0055, 0.001, 10


def round_buttons(points, weights, faces):
    """Returns points, weights and faces."""
    blocks = [block for block in pieces(edge for face in faces for edge in edges_of(face))
              if np.ptp(points[block], axis=0).max() < LARGEST_BLOCK]
    gone = {point for block in blocks for point in block}
    kept = [face for face in faces if face[0][0] not in gone]
    for block in blocks:
        here = points[block]
        middle = here.mean(axis=0)
        out = np.linalg.svd(here - middle)[2][2]  # The way in which the block is flat.
        out *= np.sign(out[2])
        right = np.cross([0, 1, 0], out)
        right /= np.linalg.norm(right)
        up, front = np.cross(out, right), ((here - middle) @ out).max()
        around = np.arange(CORNERS) * 2 * np.pi / CORNERS
        edge = middle + out * (front - DOME) + RADIUS * (np.cos(around)[:, None] * right + np.sin(around)[:, None] * up)
        uv = next(uv for face in faces for point, uv in face if point in block)
        first = len(points)
        points = np.vstack([points, edge, middle + out * front])
        weights = np.vstack([weights, np.tile(weights[block].mean(axis=0), (CORNERS + 1, 1))])
        kept += [[(first + i, uv), (first + (i + 1) % CORNERS, uv), (first + CORNERS, uv)] for i in range(CORNERS)]
    return points, weights, kept
