"""The pattern on a skirt that widens. Its picture is a straight piece of cloth that was
pulled four times as wide at the hem. Here it becomes a ring cut from flat cloth."""
import numpy as np

from .hems import edges_of, pieces


def repainted(pixels, part, repeat):
    """`repeat` is how far the pattern goes until it starts again, as shares of the picture."""
    high, wide = pixels.shape[:2]
    faces, low, top = largest_piece(part)
    along, start, length, inner, turn = ring(part, faces)
    around = 1 - along
    rows, columns = np.mgrid[int(low[1] * high):int(np.ceil(top[1] * high)),
                             int(low[0] * wide):int(np.ceil(top[0] * wide))]
    place = [(columns + 0.5) / wide, (rows + 0.5) / high]
    angle = (place[around] - (low[around] + top[around]) / 2) * turn
    radius = (place[along] - start) * length + inner
    flat = [radius * np.sin(angle) / abs(length), radius * np.cos(angle) / length]
    if along == 0:
        flat.reverse()
    source = [low[axis] + 0.5 / size + np.mod(flat[axis] - low[axis], repeat[axis])
              for axis, size in ((0, wide), (1, high))]
    result = pixels.copy()
    result[rows, columns] = between(pixels, source[0] * wide - 0.5, source[1] * high - 0.5)
    return result


def largest_piece(part):
    """The faces of the largest piece of the map, and its corners."""
    best = None
    for piece in pieces(edge for face in part.faces for edge in edges_of([(uv, uv) for _, uv in face])):
        places = part.uvs[list(piece)]
        size = np.ptp(places, axis=0).prod()
        if best is None or size > best[0]:
            best = size, set(piece), places.min(axis=0), places.max(axis=0)
    _, own, low, top = best
    return [face for face in part.faces if face[0][1] in own], low, top


def ring(part, faces):
    """The direction of the map that goes down the skirt, its start, the metres along it for
    one picture, the inner radius of the ring, and the angle in the ring for one picture."""
    middles, scales = [], []
    for face in faces:
        points, uvs = part.points[[point for point, _ in face[:3]]], part.uvs[[uv for _, uv in face[:3]]]
        sides = uvs[1:] - uvs[0]
        if abs(np.linalg.det(sides)) > 1e-9:
            middles.append(uvs.mean(axis=0))
            scales.append(np.linalg.norm(np.linalg.inv(sides) @ (points[1:] - points[0]), axis=1))
    middles, scales = np.array(middles), np.array(scales)
    along = int(np.median(scales[:, 1]) < np.median(scales[:, 0]))
    down, around = middles[:, along], middles[:, 1 - along]
    slope, _ = np.polyfit(down, scales[:, 1 - along], 1)
    start, length = (down.min() if slope > 0 else down.max()), np.median(scales[:, along]) * np.sign(slope)
    slope, width = np.polyfit((down - start) * length, scales[:, 1 - along], 1)
    return along, start, length, width / slope, slope


def between(pixels, x, y):
    """The picture at places between its pixels."""
    high, wide = pixels.shape[:2]
    left, below = np.floor(x).astype(int), np.floor(y).astype(int)
    right, up = (x - left)[..., None], (y - below)[..., None]
    at = lambda row, column: pixels[np.clip(row, 0, high - 1), np.clip(column, 0, wide - 1)]
    return ((at(below, left) * (1 - right) + at(below, left + 1) * right) * (1 - up)
            + (at(below + 1, left) * (1 - right) + at(below + 1, left + 1) * right) * up)
