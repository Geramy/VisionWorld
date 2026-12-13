"""Patterns that are printed on cloth. Each returns a color for every place on it."""
import numpy as np

from .raster import drawn

FINE = 1500  # Pixels for a metre in which a print is drawn.


def stripes(places, colors, widths):
    """Stripes across the cloth, one color and width after the other."""
    ends = np.cumsum(widths)
    at = np.mod(places[:, 1], ends[-1])
    return np.asarray(colors, float)[np.searchsorted(ends, at, side="right").clip(0, len(colors) - 1)]


def picked(picture, places, low):
    at = np.clip(((places - low) * FINE).astype(int), 0, np.array(picture.shape[1::-1]) - 1)
    return picture[at[:, 1], at[:, 0]]


def frond(chance, length):
    """A palm leaf: corners of the triangles of its fingers, with its stem at 0 and its tip up."""
    found = []
    bend = chance.uniform(-0.5, 0.5)
    for share in np.linspace(0.06, 1, 15):
        foot = np.array([bend * share * share * 0.5, share]) * length
        long = length * 0.46 * np.sin(np.pi * (0.16 + 0.8 * share)) ** 0.8
        for side in (-1, 1):
            angle = side * (1.15 - 0.75 * share) + bend * share
            way = np.array([np.sin(angle), np.cos(angle)])
            off = np.array([way[1], -way[0]]) * length * 0.026
            middle = foot + way * long * 0.45
            tip = foot + way * long - [0, long * 0.08]
            found += [(foot, middle - off, middle + off), (middle - off, middle + off, tip)]
    return np.array(found)


def palms(places, ground, colors, chance, length=0.11, apart=0.062):
    """Palm leaves in all directions, later ones over earlier ones."""
    low = places.min(axis=0) - 0.01
    size = np.ceil((np.ptp(places, axis=0) + 0.02) * FINE).astype(int)
    picture = np.tile(np.asarray(ground, np.float32), (size[1], size[0], 1))
    spots = np.stack(np.meshgrid(*(np.arange(0, top / FINE + apart, apart) for top in size)), -1).reshape(-1, 2)
    spots = spots + chance.uniform(-0.4, 0.4, spots.shape) * apart
    for spot in chance.permutation(spots):
        angle, long = chance.uniform(0, 2 * np.pi), length * chance.uniform(0.7, 1.1)
        turn = np.array([[np.cos(angle), np.sin(angle)], [-np.sin(angle), np.cos(angle)]])
        corners = (frond(chance, long) @ turn + spot).reshape(-1, 2) * FINE
        first = np.maximum(np.floor(corners.min(axis=0)).astype(int) - 2, 0)
        last = np.minimum(np.ceil(corners.max(axis=0)).astype(int) + 2, size)
        if (last <= first).any():
            continue
        numbers = np.arange(len(corners)).reshape(-1, 3)
        shape = (last - first)[::-1]
        _, covered = drawn(tuple(shape), corners - first, numbers, np.zeros((len(corners), 1)), 0.4)
        color = np.asarray(colors[chance.integers(len(colors))], np.float32) * chance.uniform(0.92, 1.06)
        picture[first[1]:last[1], first[0]:last[0]][covered] = color
    return picked(picture, places, low)
