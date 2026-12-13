"""Paints lashes on the strips that MakeHuman puts at the lids: single hairs, denser and longer
in the middle and at the outer corner, a few of them together at their ends."""
from collections import Counter

import numpy as np

from .assets import Material
from .hair_strokes import Strokes

SIZE = 1024
COLOR = (0.02, 0.016, 0.014)
# On the upper and on the lower lid: how many, and how long, as a share of the strip. Its nearer
# half points at whoever looks, so that shorter ones cannot be seen from the front.
UPPER, LOWER = (115, 1.0), (60, 0.8)
THICK = 4.2  # Pixels of the picture at the root. They end in nothing.
STEPS = 60


def strips_of(faces):
    """The faces of each strip."""
    top = {}

    def first(point):
        while top.setdefault(point, point) != point:
            point = top[point]
        return point

    for face in faces:
        for point, _ in face[1:]:
            top[first(point)] = first(face[0][0])
    strips = {}
    for face in faces:
        strips.setdefault(first(face[0][0]), []).append(face)
    return list(strips.values())


def long_sides(faces, points):
    """The points along the lid and those along the ends of the lashes, from the nose outwards."""
    edges = Counter(frozenset((face[i][0], face[i - 1][0])) for face in faces for i in range(len(face)))
    next_to = {}
    for edge, count in edges.items():
        if count == 1:
            for a, b in (tuple(edge), tuple(edge)[::-1]):
                next_to.setdefault(a, []).append(b)
    seen = Counter(point for face in faces for point, _ in face)
    corners = [point for point, count in seen.items() if count == 1]
    walks = []
    for step in next_to[corners[0]]:
        walk = [corners[0], step]
        while walk[-1] not in corners:
            walk.append(next(point for point in next_to[walk[-1]] if point != walk[-2]))
        walks.append(walk)
    # The other long side starts at the corner where the short one ends.
    short, long = sorted(walks, key=len)
    walk = [short[-2], short[-1]]
    while len(walk) < 3 or walk[-1] not in corners:
        walk.append(next(point for point in next_to[walk[-1]] if point != walk[-2]))
    sides = [side if abs(points[side[0], 0]) < abs(points[side[-1], 0]) else side[::-1] for side in (long, walk[1:])]
    return sorted(sides, key=lambda side: points[side, 2].mean())


def along(line, share):
    """Places on a line of points, where 0 is its start and 1 its end."""
    far = np.concatenate([[0], np.cumsum(np.linalg.norm(np.diff(line, axis=0), axis=1))])
    return np.column_stack([np.interp(share * far[-1], far, line[:, axis]) for axis in (0, 1)])


def hairs(count, length, random):
    """For each hair where it starts along the lid, where it ends, and how long it is."""
    start = np.sort((np.arange(count) + random.uniform(-0.35, 0.35, count)) / count).clip(0.01, 0.99)
    bunch = np.round(start * count / 3.3) * 3.3 / count
    end = start + (start - 0.42) * 0.10 + (bunch - start) * 0.55 + random.normal(0, 0.006, count)
    full = np.interp(start, [0, 0.12, 0.5, 0.8, 0.93, 1], [0.35, 0.6, 0.95, 1, 0.75, 0.4])
    return start, end, length * full * random.uniform(0.8, 1.0, count)


def lash_material(fitted, points, fullness):
    return Material(see_through=True, pixels=picture(fitted, points, fullness))


def picture(fitted, points, fullness=1.0):
    """Rows of pixels from the bottom up, with how much of each is hair."""
    strokes = Strokes(SIZE, SIZE)
    uv_of = {point: uv for face in fitted.faces for point, uv in face}
    middle = np.median([points[point, 1] for point in uv_of])
    for number, faces in enumerate(strips_of(fitted.faces)):
        lid, ends = (fitted.uvs[[uv_of[point] for point in line]] for line in long_sides(faces, points))
        is_upper = np.mean([points[point, 1] for face in faces for point, _ in face]) > middle
        count, length = UPPER if is_upper else LOWER
        # The same on both eyes would show.
        random = np.random.default_rng(number)
        start, end, long = hairs(round(count * fullness), length * (0.75 + 0.25 * fullness), random)
        for share in np.linspace(0, 1, STEPS * 4):
            at = start + (end - start) * share ** 1.6
            out = (long * share)[:, None]
            place = (along(lid, at.clip(0, 1)) * (1 - out) + along(ends, at.clip(0, 1)) * out) * SIZE
            strokes.dots(place, THICK * fullness / 2 * (1 - share) ** 0.7)
    return strokes.picture(COLOR)
