"""Buttons, loops and cords: the small things that are sewn onto cloth."""
import numpy as np

SMALL = 0.2  # Metres. Larger islands of faces are cloth and not a button.


def islands(points, faces):
    """A number for each point, the same for all that faces connect."""
    _, place = np.unique(points.round(5), axis=0, return_inverse=True)
    place = place.ravel()
    pairs = np.array([(place[a[0]], place[b[0]]) for face in faces for a, b in zip(face, face[1:] + face[:1])])
    group = np.arange(place.max() + 1)
    while True:
        low = np.minimum(group[pairs[:, 0]], group[pairs[:, 1]])
        before = group.copy()
        np.minimum.at(group, pairs[:, 0], low)
        np.minimum.at(group, pairs[:, 1], low)
        group = group[group]
        if (group == before).all():
            return group[place]


def going_along(points, weights, faces):
    """Moves each small thing as a whole with the cloth below its middle, so that no button is
    torn when somebody runs."""
    group, weights = islands(points, faces), weights.copy()
    small = [np.nonzero(group == island)[0] for island in np.unique(group)
             if np.ptp(points[group == island], axis=0).max() < SMALL]
    cloth = np.setdiff1d(np.arange(len(points)), np.concatenate([[], *small]).astype(int))
    for thing in small if len(cloth) else ():
        middle = points[thing].mean(axis=0)
        weights[thing] = weights[cloth[np.linalg.norm(points[cloth] - middle, axis=1).argmin()]]
    return weights
