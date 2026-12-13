"""Nets of points inside an outline, as a tailor rules them on cloth."""
import numpy as np

from .outlines import evenly, length_along


def filled(top, bottom, left, right):
    """A net between four lines: `top` and `bottom` have one point for each column, `left`
    and `right` one for each row, and they share their corners."""
    across, down = np.linspace(0, 1, len(top)), np.linspace(0, 1, len(left))
    u, v = np.meshgrid(across, down)
    u, v = u[..., None], v[..., None]
    sides = left[:, None] * (1 - u) + right[:, None] * u
    ends = top[None] * (1 - v) + bottom[None] * v
    corners = (top[0] * (1 - u) + top[-1] * u) * (1 - v) + (bottom[0] * (1 - u) + bottom[-1] * u) * v
    return sides + ends - corners


def curve(corners, count):
    """`count` points on a soft line through the corners."""
    corners = np.asarray(corners, float)
    padded = np.vstack([2 * corners[0] - corners[1], corners, 2 * corners[-1] - corners[-2]])
    found = []
    for a, b, c, d in zip(padded, padded[1:], padded[2:], padded[3:]):
        t = np.linspace(0, 1, 16, endpoint=False)[:, None]
        bend, twist = 2 * a - 5 * b + 4 * c - d, 3 * b - a - 3 * c + d
        found.append((2 * b + (c - a) * t + bend * t ** 2 + twist * t ** 3) / 2)
    return evenly(np.vstack([*found, corners[-1:]]), count)


def line(start, end, count):
    return np.linspace(np.asarray(start, float), np.asarray(end, float), count)


def count_for(line, step):
    return max(int(round(length_along(np.asarray(line, float))[-1] / step)) + 1, 3)


def joined(*lines):
    """One line of several that follow each other."""
    return np.vstack([lines[0], *(part[1:] for part in lines[1:])])


def mirrored(net):
    """Adds the other half of a net that begins in the middle, on its left."""
    return np.concatenate([(net * ([-1, 1] + [1] * (net.shape[-1] - 2)))[:, :0:-1], net], axis=1)
