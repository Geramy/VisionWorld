"""A straw hat with a wide brim that moves up and down a little, and a ribbon."""
from dataclasses import dataclass

import numpy as np

from .outlines import evenly, hull
from .sewing import soft
from .tiles import Tile
from .trims import Trim, strip

ROUND = 40  # Points around the hat.
ROOM = 0.014  # Metres for the hair below it.
ROW = 0.006  # How wide one round of straw is.
# From the top of the crown over the brim and back below it: share of the outline of the head,
# metres outside it, and height over the brim.
CROWN = ((0.0, 0.0, 0.112), (0.5, 0.0, 0.110), (0.78, 0.0, 0.103), (0.92, 0.0, 0.084), (0.97, 0.0, 0.045),
         (1.0, 0.0, 0.006))
BRIM = ((1.0, 0.012, 0.0), (1.0, 0.045, -0.003), (1.0, 0.08, -0.009), (1.0, 0.112, -0.019), (1.0, 0.1125, -0.0215),
        (1.0, 0.08, -0.0115), (1.0, 0.04, -0.005), (0.985, 0.0, 0.0), (0.95, 0.0, 0.04))
EDGE = len(CROWN) + 3  # The row where the brim turns back.


@dataclass
class SunHat:
    down: float = 0.073  # From the top of the head to the brim.
    back: float = 0.12  # How much it leans back: height for each metre to the front.
    ribbon: float = 0.026


def assembled(form, cut, cloth):
    return np.zeros((0, 3)), []


def of_the_head(form):
    return form.share_of(lambda name: name == "head") > 0.9


def trims(fallen, form, cut):
    head = form.points[of_the_head(form)]
    level = head[:, 1].max() - cut.down
    around = hull(head[np.abs(head[:, 1] - level) < 0.02][:, [0, 2]])
    middle = (around.min(axis=0) + around.max(axis=0)) / 2
    outline = evenly(np.vstack([around, around[:1]]), ROUND + 1)[:-1]
    for _ in range(4):
        outline = (np.roll(outline, 1, axis=0) + 2 * outline + np.roll(outline, -1, axis=0)) / 4
    ways = outline - middle
    ways /= np.linalg.norm(ways, axis=1, keepdims=True)
    outline = outline + ways * ROOM

    def ring(share, out, high):
        flat = middle + (outline - middle) * share + ways * out
        turn = np.arctan2(ways[:, 0], ways[:, 1])
        wave = (0.011 * np.cos(2 * turn) + 0.004 * np.sin(3 * turn + 1)) * (out / 0.11) ** 1.5
        lean = cut.back * (flat[:, 1] - middle[1])
        return np.stack([flat[:, 0], level + high + wave + lean, flat[:, 1]], axis=1)

    rows = np.array([ring(*step) for step in CROWN + BRIM])
    return [straw(rows, ways), band(ring, ways, cut.ribbon)]


def straw(rows, ways):
    count = len(rows)
    steps = np.linalg.norm(np.diff(rows, axis=0), axis=2).mean(axis=1)
    far = np.concatenate([[0], np.cumsum(steps)])
    far[EDGE + 1:] = 2 * far[EDGE] - far[EDGE + 1:]  # The same straw is seen from below.
    flat = 0.5 + ways[None] * (far / far[EDGE] * 0.485)[:, None, None]
    numbers = 1 + np.arange((count - 1) * ROUND).reshape(count - 1, ROUND)
    after = np.roll(np.arange(ROUND), -1)
    faces, uvs = [], []
    for k in range(ROUND):
        faces.append([0, numbers[0, k], numbers[0, after[k]]])
        uvs += [flat[0, k], flat[1, k], flat[1, after[k]]]
    for row in range(count - 2):
        for k in range(ROUND):
            n = after[k]
            faces.append([numbers[row, k], numbers[row + 1, k], numbers[row + 1, n], numbers[row, n]])
            uvs += [flat[row + 1, k], flat[row + 2, k], flat[row + 2, n], flat[row + 1, n]]
    points = np.vstack([rows[0].mean(axis=0)[None], rows[1:].reshape(-1, 3)])
    return outwards(Trim(points, [list(map(int, face)) for face in faces], np.array(uvs), "straw"))


def outwards(trim):
    """The first face is on top of the crown and has to look up."""
    a, b, c = trim.points[trim.faces[0]]
    if np.cross(b - a, c - a)[1] > 0:
        return trim
    corners = iter(np.split(trim.uvs, np.cumsum([len(face) for face in trim.faces])[:-1]))
    return Trim(trim.points, [face[::-1] for face in trim.faces], np.vstack([next(corners)[::-1] for _ in trim.faces]),
                trim.tile)


def band(ring, ways, wide):
    """Around the crown, as steep as that is there."""
    low, top = (ring(np.interp(high, [0.006, 0.045], [1.0, 0.97]), 0.0, high) for high in (0.005, 0.005 + wide))
    low, top, ways = (np.vstack([rows, rows[:1]]) for rows in (low, top, ways))
    ups = (top - low) / np.linalg.norm(top - low, axis=1, keepdims=True)
    outs = np.stack([ways[:, 0], np.zeros(len(ways)), ways[:, 1]], axis=1)
    return strip((low + top) / 2, outs, ups, wide, np.full(len(low), 0.0025), "ribbon")


def straw_tile(color):
    """One long braid of straw, sewn together in rounds."""
    def draw(high, across, pixel):
        y, x = (np.mgrid[:high, :across] + 0.5) * pixel - 0.5 * np.array([high, across])[:, None, None] * pixel
        away, turn = np.hypot(x, y), np.arctan2(x, y)
        round_ = (away + turn / (2 * np.pi) * ROW) / ROW
        inside = np.mod(round_, 1) - 0.5
        along = turn * (np.floor(round_) + 0.5) * ROW
        plait = np.sin(2 * np.pi * (along / 0.005 + np.abs(inside) * 1.3))
        chance = np.random.default_rng(6)
        stalk = np.mod(along / 0.0025 + np.floor(round_) * 17.3, 400)
        stalk = np.interp(stalk, np.arange(401), chance.normal(size=401))
        edge = np.exp(-((np.abs(inside) - 0.5) / 0.1) ** 2)
        light = 0.95 + 0.06 * plait + 0.05 * stalk - 0.3 * edge
        return light[..., None] * np.asarray(color), 0.0003 * plait * (1 - edge) - 0.0005 * edge

    return Tile(0.5, 0.5, 0.47, draw)


def ribbon_tile(color, long=0.6, wide=0.026):
    """Grosgrain: fine ribs across, and a seam along both edges."""
    def draw(high, across, pixel):
        y, x = (np.mgrid[:high, :across] + 0.5) / np.array([high, across])[:, None, None]
        ribs = np.sin(2 * np.pi * y * long / 0.0024)
        edge = soft((0.05 - np.minimum(x, 1 - x)) / 0.03)
        return ((1 + 0.05 * ribs) * (1 - 0.18 * edge))[..., None] * np.asarray(color), 0.0001 * ribs

    return Tile(0.045, 0.5, wide, draw)


DRAWN = {}
