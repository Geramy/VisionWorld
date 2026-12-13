"""Draws values that belong to points into pictures."""
import numpy as np


def drawn(size, places, triangles, values, spill=1.5):
    """A picture of `size` (high, wide) with `values` of each corner spread over `triangles`,
    whose corners lie at `places` in pixels from the bottom left, and what is covered. They
    reach `spill` pixels over their edges, so that no gaps stay."""
    picture = np.zeros((*size, values.shape[1]), np.float32)
    best = np.full(size, -np.inf, np.float32)
    for triangle in triangles:
        (ax, ay), (bx, by), (cx, cy) = corners = places[triangle]
        area = (bx - ax) * (cy - ay) - (cx - ax) * (by - ay)
        if abs(area) < 1e-9:
            continue
        low = np.maximum(np.floor(corners.min(axis=0) - spill).astype(int), 0)
        top = np.minimum(np.ceil(corners.max(axis=0) + spill).astype(int) + 1, size[::-1])
        if (top <= low).any():
            continue
        x, y = np.meshgrid(np.arange(low[0], top[0]) + 0.5, np.arange(low[1], top[1]) + 0.5)
        b = ((x - ax) * (cy - ay) - (cx - ax) * (y - ay)) / area
        c = ((bx - ax) * (y - ay) - (x - ax) * (by - ay)) / area
        shares = np.stack([1 - b - c, b, c], axis=-1)
        sides = np.linalg.norm(np.roll(corners, -2, axis=0) - np.roll(corners, -1, axis=0), axis=1)
        inside = (shares * abs(area) / sides).min(axis=-1)  # How many pixels from the closest edge.
        window = slice(low[1], top[1]), slice(low[0], top[0])
        better = (inside > -spill) & (np.minimum(inside, 0) > best[window])
        best[window][better] = np.minimum(inside, 0)[better]
        picture[window][better] = (shares @ values[triangle])[better]
    return picture, best > -np.inf


def triangles_of(faces):
    return np.vstack([faces[:, [0, 1, 2]], faces[:, [0, 2, 3]]])
