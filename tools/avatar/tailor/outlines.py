"""Lines and surfaces of points around a body."""
import numpy as np


def length_along(line):
    """How far each point is from the first one, along the line."""
    return np.concatenate([[0], np.cumsum(np.linalg.norm(np.diff(line, axis=0), axis=1))])


def evenly(line, count):
    """`count` points at equal distances on the line."""
    along = length_along(line)
    wanted = np.linspace(0, along[-1], count)
    return np.stack([np.interp(wanted, along, line[:, axis]) for axis in range(line.shape[1])], axis=1)


def hull(places):
    """The corners of the smallest convex outline around flat points, turning left."""
    def chain(order):
        kept = []
        for place in order:
            while len(kept) > 1 and cross(kept[-1] - kept[-2], place - kept[-1]) <= 1e-12:
                kept.pop()
            kept.append(place)
        return kept[:-1]

    order = places[np.lexsort((places[:, 1], places[:, 0]))]
    return np.array(chain(order) + chain(order[::-1]))


def cross(a, b):
    return a[..., 0] * b[..., 1] - a[..., 1] * b[..., 0]


def hull_radii(radii, angles):
    """Cloth goes straight over a hollow. How far it is from the middle in each direction,
    for a body that reaches as far as `radii`."""
    ways = np.stack([np.cos(angles), np.sin(angles)], axis=1)
    corners = hull(np.vstack([ways * np.maximum(radii, 0)[:, None], np.zeros((1, 2))]))
    sides = np.roll(corners, -1, axis=0) - corners
    out = np.stack([sides[:, 1], -sides[:, 0]], axis=1)
    ahead = ways @ out.T
    away = (corners * out).sum(axis=1)
    with np.errstate(divide="ignore", invalid="ignore"):
        return np.where(ahead > 1e-9, np.maximum(away, 0) / ahead, np.inf).min(axis=1)


def normals_at(points, faces):
    corners = points[faces]
    normal = np.cross(corners[:, 2] - corners[:, 0], corners[:, 3] - corners[:, 1])
    found = np.zeros_like(points)
    for corner in range(4):
        np.add.at(found, faces[:, corner], normal)
    return unit(found)


def unit(vectors):
    return vectors / np.maximum(np.linalg.norm(vectors, axis=-1, keepdims=True), 1e-12)
