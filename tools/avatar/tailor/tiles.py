"""Where the small things of a garment have their pictures, and how these are drawn."""
from dataclasses import dataclass

import numpy as np

from .sewing import Needle
from .trims import button_picture

GAP = 0.004


@dataclass
class Tile:
    wide: float  # Metres that it takes on the picture of the garment
    high: float
    real: float  # and how many metres of the thing are drawn on this width.
    draw: object  # (high, wide, metres for a pixel) -> color and height in metres
    corner: np.ndarray = None


def button_tile(color, thread, radius=0.0085):
    def draw(high, wide, pixel):
        picture, height = button_picture(wide, color, thread)
        return picture, height * 0.0009

    return Tile(0.056, 0.056, 2 * radius, draw)


def loop_tile(fabric, dye, thread, wide=0.0095, long=0.052):
    """A belt loop: cloth with a row of stitches along both edges."""
    def draw(high, across, pixel):
        places = (np.argwhere(np.ones((high, across)))[:, ::-1] + 0.5) * pixel
        needle = Needle(places, 3)
        for x in (0.0022, wide - 0.0022):
            needle.stitches(needle.line([[x, -0.01], [x, long + 0.01]]))
        for y in (0.0012, long - 0.0012):
            for nudge in (0.0, 0.0011):
                inwards = nudge if y < long / 2 else -nudge
                needle.stitches(needle.line([[0, y + inwards], [wide, y + inwards]]), long=0.0012, share=0.8)
        light, bumps = fabric(places, needle.chance)
        color = (light * needle.light)[:, None] * np.asarray(dye)
        color = color * (1 - needle.thread[:, None]) + np.asarray(thread) * needle.thread[:, None]
        return color.reshape(high, across, 3), (needle.height + bumps).reshape(high, across)

    return Tile(wide * 2.2, long * 1.6, wide, draw)


def placed(tiles, left):
    """Puts the tiles above each other from `left` on, and returns where they end."""
    below, widest = 0.0, left
    for tile in tiles.values():
        tile.corner = np.array([left + GAP, below + GAP])
        below += tile.high + 2 * GAP
        widest = max(widest, left + tile.wide + 2 * GAP)
    return widest, below


def painted(tiles, bake):
    """Draws all tiles into the pictures of a garment."""
    for tile in tiles.values():
        low = np.rint(tile.corner * bake.scale).astype(int)
        wide, high = (int(round(value * bake.scale)) for value in (tile.wide, tile.high))
        pixel = tile.real / wide
        color, height = tile.draw(high, wide, pixel)
        up, right = np.gradient(height, pixel)
        around = np.pad(color, ((4, 4), (4, 4), (0, 0)), mode="edge")
        window = slice(low[1] - 4, low[1] + high + 4), slice(low[0] - 4, low[0] + wide + 4)
        bake.color[window] = around
        bake.slopes[window] = np.pad(np.stack([-right, -up], axis=-1), ((4, 4), (4, 4), (0, 0)), mode="edge")
        bake.used[window] = True


def cord_tile(color, long=0.05, around=0.015):
    """A braided cord: small slanting threads, which meet in the middle of each strand."""
    def draw(high, across, pixel):
        y, x = np.mgrid[:high, :across] / [[[high]], [[across]]]
        strands = np.mod(x * 4, 1) - 0.5
        braid = np.sin(2 * np.pi * (y * long / 0.0026 + np.abs(strands) * 1.4))
        light = 0.9 + 0.1 * braid - 0.25 * np.abs(strands) ** 2
        return light[..., None] * np.asarray(color), 0.00012 * braid - 0.0002 * np.abs(strands)

    return Tile(around * 2, long, around, draw)
