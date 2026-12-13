"""Flip-flops: a soft sole in the outline of the foot, and a strap from between the toes to both
sides of it."""
from dataclasses import dataclass

import numpy as np

from .nets import curve
from .outlines import evenly, hull
from .sewing import soft
from .tiles import Tile
from .trims import Trim, strip

ROUND = 36  # Points around the sole.
RIM = 0.006  # How far it stands out beside the foot.
THICK = 0.013
DIMPLE = 0.0035  # From one to the next.
# The profile of the sole from the middle: share of the outline, height and how far the picture
# goes out there.
PROFILE = ((0.0, 0.0012, 0.0), (0.82, 0.0012, 0.80), (0.97, 0.0022, 0.95), (1.0, 0.0008, 0.97),
           (1.0, -0.0085, 1.0), (0.97, -THICK, 1.0), (0.0, -THICK, 1.0))


@dataclass
class FlipFlop:
    """Places on the foot as shares: across from the inner side, along from the heel."""
    gap: tuple = (0.335, 0.80)  # between the first two toes
    inner: tuple = (0.10, 0.40)  # where the strap ends on both sides
    outer: tuple = (0.91, 0.43)
    wide: float = 0.011


def assembled(form, cut, cloth):
    """No cloth falls here: all of it is made in place."""
    return np.zeros((0, 3)), []


def trims(fallen, form, cut):
    left = [sole(form), *straps(form, cut)]
    return left + [other_foot(trim) for trim in left]


def foot_of(form):
    low = form.points[:, 1].min()
    near = form.points[(form.points[:, 0] > 0) & (form.points[:, 1] < low + 0.03)]
    return low, near


def sole(form):
    low, near = foot_of(form)
    around = hull(near[:, [0, 2]])
    middle = (around.min(axis=0) + around.max(axis=0)) / 2
    outline = evenly(np.vstack([around, around[:1]]), ROUND + 1)[:-1]
    for _ in range(3):
        outline = (np.roll(outline, 1, axis=0) + 2 * outline + np.roll(outline, -1, axis=0)) / 4
    way = outline - middle
    outline = outline + way / np.linalg.norm(way, axis=1, keepdims=True) * RIM
    size = np.ptp(outline, axis=0)
    around_middle = (outline - middle) / size
    around_middle /= np.linalg.norm(around_middle, axis=1, keepdims=True)
    points, flat = [], []
    for share, high, out in PROFILE:
        ring = middle + (outline - middle) * share
        points.append(np.stack([ring[:, 0], np.full(ROUND, low + high), ring[:, 1]], axis=1))
        flat.append(0.5 + around_middle * out * 0.485)
    numbers = np.arange(len(PROFILE) * ROUND).reshape(len(PROFILE), ROUND)
    faces = []
    for a, b in zip(numbers, numbers[1:]):
        for k in range(ROUND):
            n = (k + 1) % ROUND
            faces.append([a[k], a[n], b[n], b[k]])
    points, flat = np.vstack(points), np.vstack(flat)
    # The middle ring is one place. As many points it would break when the sole is simplified.
    _, first, same = np.unique(points.round(6), axis=0, return_index=True, return_inverse=True)
    same = same.ravel()
    faces = [face for face in (tidy(same, face) for face in faces) if len(face) > 2]
    uvs = flat[[corner for face in faces for corner in face]]
    return Trim(points[first], [[int(same[corner]) for corner in face] for face in faces], uvs, "sole")


def tidy(same, face):
    """The corners of a face without those that lie on one before them."""
    return [corner for number, corner in enumerate(face) if same[corner] not in same[face[:number]]]


def straps(form, cut):
    low, near = foot_of(form)
    start, size = near[:, [0, 2]].min(axis=0), np.ptp(near[:, [0, 2]], axis=0)
    tree = form.near(near)
    gap, found = start + size * cut.gap, []
    for end, bend in ((cut.inner, 0.22), (cut.outer, 0.62)):
        end = start + size * end
        between = start + size * [bend, (cut.gap[1] + 0.02 + (end[1] - start[1]) / size[1]) / 2 + 0.07]
        way = curve([gap, between, end], 9)
        places, outs = [], []
        for x, z in way:
            hit, normal, _, _ = tree.ray_cast((x, low + 0.3, z), (0, -1, 0))
            places.append([x, low, z] if hit is None else hit)
            outs.append([0, 1, 0] if normal is None else normal)
        places, outs = np.array(places), np.array(outs)
        for _ in range(2):  # A strap goes straight over the hollows between the bones.
            places[1:-1, 1] = np.maximum(places[1:-1, 1], (places[:-2, 1] + places[2:, 1]) / 2)
            outs[1:-1] = outs[:-2] + 2 * outs[1:-1] + outs[2:]
        outs /= np.linalg.norm(outs, axis=1, keepdims=True)
        side = np.array([-1.0 if end[0] < gap[0] else 1.0, 0.35, 0]) / np.hypot(1, 0.35)
        end = places[-1]
        places = np.vstack([places[0] + [0, 0.002, 0], places[1:-1], end + side * 0.002,
                            [end[0] + side[0] * 0.001, low, end[2]]])
        outs = np.vstack([outs[:-1], side, side])
        places[0, 1] = max(places[0, 1], low + 0.012)
        along = np.gradient(places, axis=0)
        rights = np.cross(along, outs)
        rights /= np.linalg.norm(rights, axis=1, keepdims=True)
        lift = np.full(len(places), 0.003)
        wide = cut.wide * np.interp(np.linspace(0, 1, len(places)), [0, 0.25, 1], [0.6, 1, 0.95])
        found.append(strip(places, outs, rights, wide[:, None], lift, "strap", thick=0.003))
    post = np.array([[gap[0], low + 0.016, gap[1]], [gap[0], low, gap[1]]])
    ahead, right = np.tile([0.0, 0, 1], (2, 1)), np.tile([1.0, 0, 0], (2, 1))
    found.append(strip(post, ahead, right, 0.005, np.full(2, 0.002), "strap"))
    return found


def other_foot(trim):
    corners = iter(np.split(trim.uvs, np.cumsum([len(face) for face in trim.faces])[:-1]))
    return Trim(trim.points * [-1, 1, 1], [face[::-1] for face in trim.faces],
                np.vstack([next(corners)[::-1] for _ in trim.faces]), trim.tile)


def sole_tile(bed, edge):
    """Soft foam with small dimples, darker where the foot rests. Its rim has another color."""
    def draw(high, across, pixel):
        y, x = (np.mgrid[:high, :across] + 0.5) / [[[high]], [[across]]] * 2 - 1
        away = np.hypot(x, y) / 0.97
        chance = np.random.default_rng(4)
        along, beside = (y + 1) * 0.135 / DIMPLE, (x + 1) * 0.055 / DIMPLE
        dimple = np.hypot(np.mod(beside + np.round(along) * 0.5, 1) - 0.5, np.mod(along + 0.5, 1) - 0.5)
        inside = soft((0.86 - away) / 0.04)
        hollow = soft((0.34 - dimple) / 0.12) * inside
        light = 1 - 0.16 * hollow + 0.02 * chance.normal(size=x.shape) - 0.1 * np.exp(-((away - 0.86) / 0.025) ** 2)
        rim = soft((away - 0.955) / 0.012 + 0.5)[..., None]
        return (np.asarray(bed) * (1 - rim) + np.asarray(edge) * rim) * light[..., None], -0.0005 * hollow

    return Tile(0.22, 0.5, 0.11, draw)


def strap_tile(color):
    def draw(high, across, pixel):
        x = (np.mgrid[:high, :across][1] + 0.5) / across
        edge = np.minimum(x, 1 - x)
        line = np.exp(-((edge - 0.2) / 0.03) ** 2)
        return (1 - 0.18 * line)[..., None] * np.asarray(color), -0.0004 * line + 0.0006 * soft(edge / 0.12)

    return Tile(0.1, 0.3, 0.011, draw)


DRAWN = {}
