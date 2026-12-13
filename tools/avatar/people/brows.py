"""Paints eyebrows hair by hair, and lays the picture on the skin. The places are those of the
picture of MakeHuman's skin, which is the same for everybody and about a metre long."""
from dataclasses import dataclass

import numpy as np

from .assets import Fitted, Material
from .hair_strokes import Strokes

SIZE = (1024, 512)
MIDDLE = 0.4831  # Both brows mirror each other here and share one picture.
# From the nose outwards: how far from the middle of the face, and u, which grows downwards.
LINE = np.array([[0.0120, 0.8292], [0.0200, 0.8266], [0.0300, 0.8236], [0.0400, 0.8214], [0.0480, 0.8212],
                 [0.0545, 0.8232], [0.0595, 0.8262]])
ARCH_AT = 0.0440
LOW, HIGH = np.array([0.008, 0.8120]), np.array([0.0640, 0.8380])  # Around all hairs.
LIFT = 0.004  # Decimetres above the skin.
STEPS = 150


@dataclass
class Brow:
    color: tuple = (0.35, 0.3, 0.26)  # As it is shown, from 0 to 1.
    thick: float = 0.0085
    full: float = 1.0  # How many hairs, where 1 is many.
    arch: float = 0.0  # How much higher than usual its highest place is.
    raised: float = 0.0  # How much higher all of it is, in metres.
    fall: float = 0.0  # How much lower than usual the outer end is, in metres.
    seed: int = 1


def line_of(brow):
    line = LINE.copy()
    line[:, 1] -= brow.raised + brow.arch * 0.004 * np.exp(-((line[:, 0] - ARCH_AT) / 0.013) ** 2)
    line[:, 1] += brow.fall * (line[:, 0] - line[0, 0]) / np.ptp(line[:, 0])
    return line


def along(line, share):
    """Places on a line, where 0 is its start and 1 its end, and which way it goes there."""
    far = np.concatenate([[0], np.cumsum(np.linalg.norm(np.diff(line, axis=0), axis=1))])
    fine = np.linspace(0, far[-1], 400)
    smooth = np.column_stack([np.polynomial.Polynomial.fit(far, line[:, axis], 4)(fine) for axis in (0, 1)])
    way = np.gradient(smooth, axis=0)
    way /= np.linalg.norm(way, axis=1, keepdims=True)
    at = (share.clip(0, 1) * 399).astype(int)
    return smooth[at], way[at]


def picture(brow, low=LOW, high=HIGH):
    """Hairs at the nose stand up. Further out the lower ones lean outwards, and the upper ones
    bend down to meet them."""
    random = np.random.default_rng(brow.seed)
    count = round(620 * brow.full)
    share = np.sort(random.uniform(0, 1, count) ** 0.9)
    across = random.triangular(-0.5, -0.12, 0.5, count)  # Below zero is below the line.
    width = np.interp(share, [0, 0.1, 0.45, 0.75, 1], [0.75, 1, 0.95, 0.62, 0.12]) * brow.thick
    root, way = along(line_of(brow), share)
    up = np.column_stack([way[:, 1], -way[:, 0]])  # u grows downwards.
    root = root + up * (across * width)[:, None]
    lean = np.interp(share, [0, 0.1, 0.25, 0.5, 1], [1.45, 1.15, 0.62, 0.36, 0.12]) - (across + 0.5) * \
        np.interp(share, [0, 0.15, 0.4, 1], [0.1, 0.45, 0.75, 0.35]) + random.normal(0, 0.10, count)
    length = np.interp(share, [0, 0.15, 0.5, 1], [0.0058, 0.0078, 0.0082, 0.0052]) * random.uniform(0.65, 1.1, count)
    length *= min(brow.thick / Brow.thick, 1) ** 0.5  # Or narrow ones would look bushy.
    strokes, place = Strokes(*SIZE), root.copy()
    pixels = np.array(SIZE) / (high - low)
    for step in np.linspace(0, 1, STEPS):
        strokes.dots((place - low) * pixels, 0.85 * (0.75 + 0.25 * np.sin(step * np.pi)) * (1 - step ** 3))
        # The ends turn further towards the line.
        angle = lean * (1 - 0.55 * step)
        place = place + (way * np.cos(angle)[:, None] + up * np.sin(angle)[:, None]) * (length / STEPS)[:, None]
    return strokes.picture(brow.color)


def painted_brows(brow, normals, faces, uvs):
    """The skin around the brows once more, a little higher, with the hairs on it."""
    chosen = []
    for face in faces:
        own = uvs[[uv for _, uv in face]]
        at = np.column_stack([np.abs(own[:, 1] - MIDDLE), own[:, 0]])
        if (at.max(axis=0) > LOW).all() and (at.min(axis=0) < HIGH).all():
            chosen.append((face, at))
    places = np.vstack([at for _, at in chosen])
    low, high = places.min(axis=0), places.max(axis=0)
    used = np.unique([point for face, _ in chosen for point, _ in face])
    number = {point: index for index, point in enumerate(used.tolist())}
    count = iter(range(len(places)))
    card = [[(number[point], next(count)) for point, _ in face] for face, _ in chosen]
    fitted = Fitted(card, (places - low) / (high - low), np.repeat(used[:, None], 3, axis=1),
                    np.tile([1.0, 0.0, 0.0], (len(used), 1)), normals[used] * LIFT, [(0, 0, 0)] * 3)
    return fitted, Material(see_through=True, pixels=picture(brow, low, high))
