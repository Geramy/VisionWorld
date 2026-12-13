"""Puts a collar on a shirt that has fallen already: it stands up from the neckline, folds over
and lies on the shirt."""
from dataclasses import dataclass

import numpy as np
from mathutils.bvhtree import BVHTree

from .outlines import evenly, length_along, normals_at, unit
from .panels import Panel
from .sewing import soft

THICK = 0.0016  # Of the two layers of cloth with their lining, in metres.
OVER = 0.005  # So far over the shirt it lies.
TURNED = 0.006  # Its edge is turned under by this much.


@dataclass
class Collar:
    stand: float = 0.026  # How high it stands behind,
    fall: float = 0.042  # how wide it lies there
    point: float = 0.064  # and at its points in front.
    forwards: float = 0.026  # So far the points reach down along the neckline.
    begins: float = 0.3  # This share of the way from the lowest place of the neckline to the shoulder.


def neckline(panels, begins):
    """The points along the neckline from the left in front around the back to the right."""
    front, back = (next(panel for panel in panels if panel.name == name) for name in ("front", "back"))
    lines = []
    for panel in (front, back):
        count = len(panel.lines["neck"])
        low = (panel.net.shape[1] - count) // 2
        lines.append(panel.net[0, low:low + count])
    ahead, behind = lines
    middle = len(ahead) // 2
    first = middle + int(round(middle * begins))
    return np.concatenate([ahead[first:-1], behind, ahead[1:len(ahead) - first]])


def evened(values, rounds):
    """Softer along the collar. Its ends stay."""
    values = values.copy()
    for _ in range(rounds):
        values[1:-1] += (values[:-2] + values[2:] - 2 * values[1:-1]) * 0.25
    return values


def with_collar(points, panels, body, collar):
    """`body` is the tree of the skin. Returns the points and panels with those of the collar."""
    ring = neckline(panels, collar.begins)
    faces = np.vstack([panel.faces() for panel in panels])
    shirt = BVHTree.FromPolygons(points.tolist(), faces.tolist())
    line = points[ring]
    line = evenly(evened(line, 4), len(line))
    way = unit(np.gradient(evened(line, 20), axis=0))
    out = unit(evened(normals_at(points, faces)[ring], 20))
    down = unit(np.cross(way, out))
    down = unit(evened(down * np.sign((down @ [0, -1, 0]).sum()), 20))
    # 1 behind and at the sides of the neck, 0 at both ends, where it lies flat on the chest.
    along = length_along(line)
    end = np.minimum(along, along[-1] - along)
    stands = soft(end / 0.11)[:, None]
    ends = soft(1 - end / 0.09)[:, None]
    up = unit(-down * (1 - 0.85 * stands) + np.array([0, 1.0, 0]) * 0.85 * stands)
    high = 0.004 + (collar.stand - 0.004) * stands
    wide = high + (collar.fall - 0.004) * (1 - ends) + (collar.point - 0.004) * ends
    forwards = way * np.where(along < along[-1] / 2, -1, 1)[:, None] * collar.forwards * ends

    rows = [line, line + up * high * 0.5 + out * 0.0005, line + up * high * 0.93 + out * 0.001,
            line + up * high + out * 0.003, line + up * high * 0.9 + out * 0.0055]
    for _ in range(10):  # The fold runs softly over the corners at the shoulders.
        rows[1:] = [outside(evened(row, 3), body, 0.0015 * number) for number, row in enumerate(rows[1:], 2)]
    top = rows[-1]
    for share in np.linspace(0, 1, 8)[1:]:
        rows.append(top + (down * wide + forwards) * share + out * 0.002)
    firm = 5
    for _ in range(25):
        for number in range(firm, len(rows)):
            before, after = rows[number - 1], rows[min(number + 1, len(rows) - 1)]
            if number < len(rows) - 1:
                rows[number] = rows[number] * 0.6 + (before + after) * 0.2
            rows[number] = outside(evened(rows[number], 2), shirt, OVER + THICK)
    under = [rows[-1] - out * THICK, rows[-1] - out * THICK - down * TURNED]
    net = np.stack(rows + under)
    # The ends are turned under as well.
    inwards = [unit(net[:, 1] - net[:, 0]), unit(net[:, -2] - net[:, -1])]
    tucked = [net[:, at] - out[at] * THICK + towards * TURNED for at, towards in zip((0, -1), inwards)]
    net[0] = points[ring]
    tucked[0][0], tucked[1][0] = net[0, 0], net[0, -1]
    net = np.concatenate([tucked[0][:, None], net, tucked[1][:, None]], axis=1)
    return np.vstack([points, net[1:].reshape(-1, 3)]), [*panels, panel_of(net, ring, len(points), len(under))]


def outside(places, tree, room):
    """Moves what is closer than `room` to a surface, or below it, away from it."""
    places = places.copy()
    for number, place in enumerate(places):
        near, normal, _, away = tree.find_nearest(place.tolist())
        near, normal = np.array(near), np.array(normal)
        over = (place - near) @ normal
        if over < room and away < 0.03:
            places[number] = place + normal * (room - over)
    return places


def panel_of(net, ring, first, under):
    rows, columns = net.shape[:2]
    numbers = first + np.arange((rows - 1) * columns).reshape(rows - 1, columns)
    numbers = np.vstack([np.concatenate([ring[:1], ring, ring[-1:]]), numbers])
    deep = np.vstack([np.zeros(columns), np.cumsum(np.linalg.norm(np.diff(net, axis=0), axis=2), axis=0)])
    widest = net[5]
    across = np.concatenate([[0], np.cumsum(np.maximum(np.linalg.norm(np.diff(widest, axis=0), axis=1), 0.002))])
    flat = np.stack([np.tile(across, (rows, 1)), -deep], axis=-1)
    edge = flat[rows - under - 1]
    lines = {"edge": edge, "fold": flat[3], "end_a": flat[3:, 1], "end_b": flat[3:, -2]}
    return Panel("collar", numbers, flat, lines, rows=tuple(range(rows)), columns=tuple(range(1, columns - 1, 2)),
                 pins=np.ones((rows, columns)))
