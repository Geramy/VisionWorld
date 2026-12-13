"""Cloth that goes softly over what is below it: the seam between the legs, and the chest."""
import numpy as np

from .hanging import smooth
from .hems import edges_of

# Cloth of both sides meets in a point if it has neighbours this far on either side.
SIDE = 0.002
# Around the lowest point of the seam the legs take this share, and it changes sides over
# this width.
SEAT, SEAT_TIMES, LEGS, SIDES = 0.12, 12, 0.85, 0.06
# The tip of the chest goes in this far. The body right below it would come through.
CHEST, DEEP, BELOW = 0.09, 0.012, 0.045

# The edge of a shirt is softened up to this far above it.
HEM, HEM_TIMES = 0.12, 10


class Net:
    """Which points of a mesh are beside each other. Points at the same place count as one."""

    def __init__(self, points, faces):
        _, place = np.unique(points.round(4), axis=0, return_inverse=True)
        self.place = place.ravel()
        self.sides = np.array(sorted({tuple(sorted((self.place[a], self.place[b])))
                                      for face in faces for a, b in edges_of(face) if self.place[a] != self.place[b]}))
        self.size = self.place.max() + 1

    def mixed(self, values, share, times):
        """The values of each point after it took `share` of the mean around it, so many times."""
        result, part = np.zeros((self.size, values.shape[1])), np.zeros((self.size, 1))
        result[self.place], part[self.place] = values, share[:, None]
        counts = np.bincount(self.sides.ravel(), minlength=self.size)[:, None]
        for _ in range(times):
            around = np.zeros_like(result)
            np.add.at(around, self.sides[:, 0], result[self.sides[:, 1]])
            np.add.at(around, self.sides[:, 1], result[self.sides[:, 0]])
            result = result * (1 - part) + (result + around) / (1 + counts) * part
        return result[self.place]

    def between(self, points):
        """The points where cloth of the left and the right side meets."""
        across, least, most = np.zeros(self.size), np.full(self.size, np.inf), np.full(self.size, -np.inf)
        across[self.place] = points[:, 0]
        for a, b in (self.sides.T, self.sides.T[::-1]):
            np.minimum.at(least, a, across[b])
            np.maximum.at(most, a, across[b])
        return np.nonzero(((least < -SIDE) & (most > SIDE))[self.place])[0]


def soft_seat(points, weights, faces, left, right):
    """Lets the seam between the legs go with both of them, `left` and `right` in the columns.
    Alone it stays with the hips, and when somebody sits it hangs down between the thighs."""
    net = Net(points, faces)
    middle = net.between(points)
    lowest = points[middle[points[middle, 1].argmin()]]
    share = smooth(1 - np.linalg.norm(points - lowest, axis=1) / SEAT)
    thighs, side = np.zeros_like(weights), smooth(points[:, 0] / SIDES + 0.5)
    thighs[:, left], thighs[:, right] = side, 1 - side
    return net.mixed(weights + (thighs - weights) * share[:, None] * LEGS, share, SEAT_TIMES)


def soft_hem(points, weights, faces):
    """Lets points beside each other at the edge of a shirt follow the legs alike. The skin
    below them does not, and the edge would be ragged whenever a thigh is raised."""
    lowest = points[np.unique([corner[0] for face in faces for corner in face]), 1].min()
    return Net(points, faces).mixed(weights, smooth((lowest + HEM - points[:, 1]) / HEM), HEM_TIMES)


def tips(points, faces, above):
    """The foremost point of cloth on either side of the chest, which begins at `above`."""
    used = np.unique([corner[0] for face in faces for corner in face])
    sides = [used[(points[used, 0] * side > 0.03) & (points[used, 1] > above)] for side in (-1, 1)]
    return [points[side[points[side, 2].argmax()]] for side in sides]


def below(tips, points):
    """Which points of the body lie right below the tips."""
    return np.min([np.linalg.norm(points - tip, axis=1) for tip in tips], axis=0) < BELOW


def soft_chest(points, faces, slides, tips):
    """Cloth does not follow a breast into its point. The sliders move it as softly."""
    net = Net(points, faces)
    share = np.max([smooth(1 - np.linalg.norm(points - tip, axis=1) / CHEST) for tip in tips], axis=0)
    soft = points
    while np.linalg.norm(soft - points, axis=1).max() < DEEP:
        soft = net.mixed(soft, share, 1)
        slides = {name: net.mixed(offsets, share, 1) for name, offsets in slides.items()}
    return soft, slides
