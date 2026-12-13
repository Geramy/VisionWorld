"""Buttons, belt loops and cords: small things that are sewn onto the cloth. Each has its own
tile on the picture, larger than life, as people look at them from close by."""
from dataclasses import dataclass

import numpy as np

from .sewing import soft


@dataclass
class Trim:
    points: np.ndarray
    faces: list  # corners, turning left when seen from outside
    uvs: np.ndarray  # from 0 to 1 in its tile, one for each corner of each face, in a row
    tile: str


@dataclass
class Spot:
    """A place on the cloth, with the ways to the right, up and out of it."""
    place: np.ndarray
    right: np.ndarray
    up: np.ndarray
    out: np.ndarray

    def at(self, x, y, z):
        return self.place + np.stack([x, y, z], axis=-1) @ np.stack([self.right, self.up, self.out])


def spot(place, out, up):
    out = out / np.linalg.norm(out)
    right = np.cross(up, out)
    right /= np.linalg.norm(right)
    return Spot(place, right, np.cross(out, right), out)


SIDES = 14
# Rings of a button from its middle: share of the radius and height in metres.
RINGS = ((0.5, 0.0017), (0.74, 0.0027), (0.93, 0.0025), (1.0, 0.0015), (0.93, 0.0))


def button(where, radius):
    angles = 2 * np.pi * np.arange(SIDES) / SIDES
    x, y = np.cos(angles), np.sin(angles)
    points = [where.at(np.zeros(1), np.zeros(1), np.full(1, RINGS[0][1]))]
    flat = [np.full((1, 2), 0.5)]
    for share, high in RINGS:
        points.append(where.at(x * radius * share, y * radius * share, np.full(SIDES, high)))
        flat.append(0.5 + 0.47 * min(share + (0.04 if high == 0 else 0), 1.0) * np.stack([x, y], axis=1))
    faces = [[0, 1 + k, 1 + (k + 1) % SIDES] for k in range(SIDES)]
    for ring in range(len(RINGS) - 1):
        a, b = 1 + ring * SIDES, 1 + (ring + 1) * SIDES
        faces += [[a + k, b + k, b + (k + 1) % SIDES, a + (k + 1) % SIDES] for k in range(SIDES)]
    flat = np.vstack(flat)
    return Trim(np.vstack(points), faces, flat[[corner for face in faces for corner in face]], "button")


def button_picture(size, color, thread):
    """Color and height of a button with four holes and the thread that holds it."""
    y, x = (np.mgrid[:size, :size] + 0.5) / size * 2 - 1
    x, y = x / 0.94, y / 0.94
    away = np.hypot(x, y)
    chance = np.random.default_rng(5)
    shine = 1 + 0.05 * np.sin(5 * x + 3 * np.sin(2.3 * y)) + 0.02 * chance.normal(size=x.shape)
    height = 0.5 * soft((0.62 - np.abs(away - 0.8)) / 0.1 - 4) + 0.3 * np.exp(-((away - 0.78) / 0.12) ** 2)
    light = shine * (1 - 0.25 * np.exp(-((away - 0.6) / 0.05) ** 2))
    picture = light[..., None] * np.asarray(color)
    for left, up in ((-1, -1), (1, -1), (-1, 1), (1, 1)):
        hole = np.hypot(x - 0.21 * left, y - 0.21 * up)
        inside = soft((0.115 - hole) / 0.03 + 0.5)[..., None]
        picture = picture * (1 - inside) + 0.05 * inside
        height -= 0.5 * inside[..., 0]
    for up in (-1, 1):
        strand = soft((0.06 - np.abs(y - 0.21 * up)) / 0.03 + 0.5) * soft((0.23 - np.abs(x)) / 0.03 + 0.5)
        twist = 0.85 + 0.15 * np.sin(70 * (x + 0.6 * y))
        picture = picture * (1 - strand[..., None]) + (strand * twist)[..., None] * np.asarray(thread)
        height += 0.35 * strand
    return np.clip(picture, 0, 1), height


def strip(places, outs, rights, wide, lift, tile="loop", thick=0.0012):
    """A flat band along `places`, which stands `lift` over the cloth at each of them."""
    middle = places + outs * lift[:, None]
    side = rights * wide / 2
    inner = np.minimum(lift, thick)[:, None] * outs
    rows = np.stack([middle - side - inner, middle - side, middle + side, middle + side - inner], axis=1)
    count = len(places)
    numbers = np.arange(count * 4).reshape(count, 4)
    along = np.linspace(0, 1, count)
    flat = np.stack([np.tile([0.0, 0.08, 0.92, 1.0], (count, 1)), np.repeat(along[:, None], 4, axis=1)], axis=-1)
    flat = flat.reshape(-1, 2)
    faces = [[numbers[r + 1, c], numbers[r + 1, c + 1], numbers[r, c + 1], numbers[r, c]]
             for r in range(count - 1) for c in range(3)]
    faces = [list(map(int, face)) for face in faces]
    return Trim(rows.reshape(-1, 3), faces, flat[[corner for face in faces for corner in face]], tile)


def cord(line, outs, radius, tile="cord", sides=6, turns=1.0):
    """A round cord along `line`. Its ends are closed."""
    way = np.gradient(line, axis=0)
    way /= np.linalg.norm(way, axis=1, keepdims=True)
    right = np.cross(way, outs)
    right /= np.linalg.norm(right, axis=1, keepdims=True)
    out = np.cross(right, way)
    angles = 2 * np.pi * np.arange(sides) / sides
    rows = (line[:, None] + radius * (np.cos(angles)[None, :, None] * right[:, None] +
                                      np.sin(angles)[None, :, None] * out[:, None]))
    count = len(line)
    points = np.vstack([rows.reshape(-1, 3), line[:1], line[-1:]])
    faces, flat = [], []
    for r in range(count - 1):
        for k in range(sides):
            n = (k + 1) % sides
            faces.append([r * sides + k, r * sides + n, (r + 1) * sides + n, (r + 1) * sides + k])
            low, top = r / (count - 1), (r + 1) / (count - 1)
            flat += [(k / sides, low), ((k + 1) / sides, low), ((k + 1) / sides, top), (k / sides, top)]
    for end, centre, flipped in ((0, count * sides, True), (count - 1, count * sides + 1, False)):
        for k in range(sides):
            n = (k + 1) % sides
            faces.append([centre, end * sides + (n if flipped else k), end * sides + (k if flipped else n)])
            flat += [(0.5, end / (count - 1)), (0.4, end / (count - 1)), (0.6, end / (count - 1))]
    return Trim(points, faces, np.array(flat, float), tile)
