"""Sunglasses: a thick frame with dark lenses, which sits on the nose and the ears."""
from dataclasses import dataclass

import numpy as np

from .outlines import evenly
from .sun_hat import of_the_head
from .tiles import Tile
from .trims import Trim

ROUND = 24  # Points around a lens.
BAR = 0.0042  # How high the bars beside the head are, half of it.


@dataclass
class Sunglasses:
    """In metres. A lens is seen from the front: its corners from the nose outwards."""
    corners: tuple = ((0.0, 0.010), (0.004, 0.019), (0.028, 0.022), (0.051, 0.021), (0.0545, 0.014), (0.050, -0.010),
                      (0.038, -0.020), (0.018, -0.020), (0.004, -0.008))
    bridge: float = 0.018  # Between the two lenses.
    rim: float = 0.0042
    brow: float = 0.0025  # How much wider the rim is above.
    thick: float = 0.0045
    ahead: float = 0.011  # Before the bridge of the nose.
    below: float = 0.006  # The middle of the lenses lies so far below it.
    bent: float = 5.0  # How much the front goes back to the sides.


def assembled(form, cut, cloth):
    return np.zeros((0, 3)), []


def measures(form):
    """The bridge of the nose and the place above the left ear."""
    head = form.points[of_the_head(form)]
    lower = head[head[:, 1] < (head[:, 1].min() + head[:, 1].max()) / 2]  # Above, the skull is wider than the ears.
    ear = lower[lower[:, 0] > lower[:, 0].max() - 0.014]
    middle = head[:, 2].mean()
    heights = np.linspace(ear[:, 1].min() - 0.02, ear[:, 1].max() + 0.03, 60)
    tree = form.near(head)
    hits = [tree.ray_cast((0.0, high, middle + 0.3), (0, 0, -1))[0] for high in heights]
    line = np.array([hit for hit in hits if hit is not None])
    tip = line[:, 2].argmax()
    above = line[tip:]
    deepest = above[: max(3, int(0.05 / (heights[1] - heights[0])))]
    return deepest[deepest[:, 2].argmin()], ear[ear[:, 1].argmax()]


def trims(fallen, form, cut):
    nose, ear = measures(form)
    left = [*lens(nose, cut), bar(form, nose, ear, cut)]
    return left + [mirrored(trim) for trim in left] + [bridge(nose, cut)]


def outline(cut):
    corners = np.array(cut.corners + cut.corners[:1])
    line = evenly(corners, ROUND + 1)[:-1]
    for _ in range(2):
        line = (np.roll(line, 1, axis=0) + 4 * line + np.roll(line, -1, axis=0)) / 6
    return line + [cut.bridge / 2, 0]


def on_front(flat, nose, cut, back=0.0):
    """Places on the bent front: `flat` is (from the nose to the left, up)."""
    z = nose[2] + cut.ahead - cut.bent * np.maximum(np.abs(flat[:, 0]) - 0.01, 0) ** 2 - back
    return np.stack([flat[:, 0], nose[1] - cut.below + flat[:, 1], z], axis=1)


def lens(nose, cut):
    inner = outline(cut)
    way = inner - inner.mean(axis=0)
    way /= np.linalg.norm(way, axis=1, keepdims=True)
    outer = inner + way * (cut.rim + cut.brow * np.clip(way[:, 1:], 0, 1))
    glass = inner + way * 0.0005
    rows = [on_front(inner, nose, cut, cut.thick * 0.45), on_front(inner, nose, cut), on_front(outer, nose, cut),
            on_front(outer, nose, cut, cut.thick), on_front(inner, nose, cut, cut.thick),
            on_front(inner, nose, cut, cut.thick * 0.45)]
    faces = [[row * ROUND + k, (row + 1) * ROUND + k, (row + 1) * ROUND + n, row * ROUND + n]
             for row in range(len(rows) - 1) for k, n in pairs()]
    frame = Trim(np.vstack(rows), faces, np.full((4 * len(faces), 2), 0.5), "frame")
    middle = glass.mean(axis=0)
    ring = middle + (glass - middle) * 0.55
    flat = [middle[None], ring, glass]
    front = [on_front(part, nose, cut, cut.thick * 0.45 - bulge) for part, bulge in zip(flat, (0.0022, 0.0015, 0.0))]
    points = np.vstack(front)
    faces = [[0, 1 + n, 1 + k] for k, n in pairs()]
    faces += [[1 + k, 1 + n, 1 + ROUND + n, 1 + ROUND + k] for k, n in pairs()]
    size = np.ptp(glass, axis=0)
    uv = (np.vstack(flat) - glass.min(axis=0)) / size * 0.94 + 0.03
    front = facing(Trim(points, faces, uv[[c for face in faces for c in face]], "lens"), [0, 0, 1])
    behind = facing(Trim(points - [0, 0, 0.0006], faces, front.uvs.copy(), "lens"), [0, 0, -1])
    return [facing(frame, [0, 0, 1], number=ROUND), front, behind]


def pairs():
    return [(k, (k + 1) % ROUND) for k in range(ROUND)]


def facing(trim, way, number=0):
    """Turns all faces so that the one with this number looks that way."""
    a, b, c = trim.points[trim.faces[number][:3]]
    return trim if np.cross(b - a, c - a) @ np.array(way, float) > 0 else turned(trim)


def turned(trim):
    corners = iter(np.split(trim.uvs, np.cumsum([len(face) for face in trim.faces])[:-1]))
    return Trim(trim.points, [face[::-1] for face in trim.faces],
                np.vstack([next(corners)[::-1] for _ in trim.faces]), trim.tile)


def mirrored(trim):
    other = turned(trim)
    return Trim(other.points * [-1, 1, 1], other.faces, other.uvs, other.tile)


def box(line, up, side):
    """A square bar along `line`. `up` and `side` are half of its size at each place."""
    rows = np.stack([line - up - side, line + up - side, line + up + side, line - up + side], axis=1)
    numbers = np.arange(len(line) * 4).reshape(-1, 4).tolist()
    faces = [[a[k], a[(k + 1) % 4], b[(k + 1) % 4], b[k]] for a, b in zip(numbers, numbers[1:]) for k in range(4)]
    faces += [numbers[0][::-1], numbers[-1]]
    trim = Trim(rows.reshape(-1, 3), faces, np.full((4 * len(faces), 2), 0.5), "frame")
    away = rows[0].mean(axis=0) - rows[1].mean(axis=0)
    return facing(trim, away, number=len(faces) - 2)


def bar(form, nose, ear, cut):
    """From the outer corner of the frame along the head to the ear, and down behind it."""
    flat, skin = outline(cut), form.near(form.points[of_the_head(form)])
    corner = flat[(flat[:, 0] * 0.6 + flat[:, 1]).argmax()] + [cut.rim, -0.002]
    start = on_front(corner[None], nose, cut, cut.thick * 0.6)[0]
    over = ear + [-0.005, BAR, 0.012]
    way = start + (over - start) * np.linspace(0.04, 1, 6)[:, None]
    for place in way:
        hit = skin.ray_cast((0.2, place[1], place[2]), (-1, 0, 0))[0]
        if hit is not None:
            place[0] = max(place[0], hit[0] + 0.0028)
    way[-1, 0] = way[-2, 0]
    line = np.vstack([start + [-0.003, 0, 0.001], way, way[-1] + [-0.003, -0.003, -0.016],
                      way[-1] + [-0.008, -0.016, -0.03]])
    up = np.tile([0.0, 1.0, 0.0], (len(line), 1))
    up[-2:] = [[0, 0.95, -0.3], [0, 0.8, -0.6]]
    high = BAR * np.interp(np.linspace(0, 1, len(line)), [0, 0.3, 0.8, 1], [1.15, 1.0, 0.8, 0.55])
    return box(line, up * high[:, None], np.array([[1.0, 0, 0]]) * 0.0016)


def bridge(nose, cut):
    flat = outline(cut)
    wide = flat[:, 0].min()
    x = np.array([-1, -0.5, 0.5, 1]) * (wide - cut.rim * 0.3)
    line = on_front(np.stack([x, np.array([0.011, 0.0135, 0.0135, 0.011])], axis=1), nose, cut, cut.thick / 2)
    return box(line, np.array([[0, 0.0028, 0]]), np.array([[0, 0, 1.0]]) * cut.thick / 2)


def frame_tile(color):
    def draw(high, across, pixel):
        return np.tile(np.asarray(color, float), (high, across, 1)), np.zeros((high, across))

    return Tile(0.02, 0.02, 0.02, draw)


def lens_tile(top, low):
    """Darker above, as sunglasses are."""
    def draw(high, across, pixel):
        share = ((np.arange(high) + 0.5) / high)[:, None, None]
        return np.broadcast_to(np.asarray(low) + (np.asarray(top) - np.asarray(low)) * share,
                               (high, across, 3)).copy(), np.zeros((high, across))

    return Tile(0.05, 0.04, 0.055, draw)


DRAWN = {}
