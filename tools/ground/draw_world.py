#!/usr/bin/env python3
"""Draws the land that the server makes from a seed: from above at 2, 16 and 64 km, and
all around from eye height. For looking at changes of the land before anyone walks on it.

Needs numpy and pillow, as make_textures.py does, and the program vw_land_heights:
  cmake --build --preset release --target vw_land_heights
  python tools/ground/draw_world.py build/release/tools/ground/vw_land_heights out.png 1 2 3
"""
import argparse
import subprocess

import numpy as np
from PIL import Image, ImageDraw

SIDE = 420
WIDTHS = (64000, 16000, 2000)
EYE = 1.7
SAND, GRASS, ROCK, SNOW = ([.72, .58, .35], [.22, .35, .10], [.34, .31, .29], [.90, .93, .97])
SHALLOW, DEEP, HAZE = ([.10, .36, .42], [.015, .10, .21], [.55, .68, .82])
SUN = np.array([-1.0, 1.3, -1.0]) / np.linalg.norm([-1.0, 1.3, -1.0])


def heights(program, seed, x, z, metres, samples):
    """Rows of height, warmth, moisture and the level of the water."""
    made = subprocess.run([program, *map(str, (seed, x, z, metres, samples))],
                          check=True, stdout=subprocess.PIPE).stdout
    return np.frombuffer(made, np.float32).reshape(samples, samples, 4)


def step(begin, end, value):
    part = np.clip((value - begin) / (end - begin), 0, 1)
    return (part * part * (3 - 2 * part))[..., None]


def colors(height, level, metres_apart, snow_from, relief=1.0):
    """What grows or lies there, in the light of the afternoon."""
    south, east = np.gradient(height, metres_apart)
    up = 1 / np.sqrt(1 + east**2 + south**2)
    # As in GroundMix.h.
    bare = np.maximum(step(snow_from - 80, snow_from - 15, height + (1 - up) * 150), step(.8, .62, up))
    white = step(snow_from, snow_from + 35, height) * step(.66, .8, up)
    color = np.array(SAND) + (np.array(GRASS) - SAND) * step(2, 4, height)
    color = color + (ROCK - color) * bare
    color = color + (SNOW - color) * white
    east, south = east * relief, south * relief
    light = (SUN[1] - east * SUN[0] - south * SUN[2]) / np.sqrt(1 + east**2 + south**2)
    color = color * (.3 + .7 * np.clip(light / SUN[1], 0, 1.4))[..., None]
    water = SHALLOW + (np.array(DEEP) - SHALLOW) * step(0, 14, level - height)
    return np.where((height > level)[..., None], color, water)


def picture(linear):
    linear = np.clip(linear, 0, 1)
    shown = np.where(linear <= .0031308, linear * 12.92, 1.055 * linear ** (1 / 2.4) - .055)
    return Image.fromarray((shown * 255 + .5).astype(np.uint8))


def from_above(land, metres, snow_from):
    apart = metres / land.shape[0]
    # Far away the slopes are drawn steeper, or nothing would be seen of them.
    return picture(colors(land[..., 0], land[..., 3], apart, snow_from, relief=np.clip(apart / 6, 1, 4)))


def from_the_ground(land, metres, snow_from, width=1600, rows=SIDE):
    """The whole round, north in the middle. Goes outwards and paints what rises higher
    than all before it."""
    height, apart = land[..., 0], metres / land.shape[0]
    color, middle = colors(height, land[..., 3], apart, snow_from), land.shape[0] // 2
    height = np.maximum(height, land[..., 3])
    eye = max(0.0, height[middle, middle]) + EYE
    ways = (np.arange(width) / width * 2 - 1) * np.pi
    horizon, per_radian = rows * 6 // 10, width / (2 * np.pi)
    view = np.array([.30, .50, .85]) + (np.array(HAZE) - [.30, .50, .85]) * np.clip(
        np.arange(rows) / horizon, 0, 1)[:, None, None]
    view = np.broadcast_to(view, (rows, width, 3)).copy()
    lowest = np.full(width, rows)
    away = 2 * apart
    while away < metres / 2 - 2 * apart:
        east, south = middle + np.sin(ways) * away / apart, middle - np.cos(ways) * away / apart
        column, row = east.astype(int), south.astype(int)
        a, b = east - column, south - row
        ground = ((height[row, column] * (1 - a) + height[row, column + 1] * a) * (1 - b) +
                  (height[row + 1, column] * (1 - a) + height[row + 1, column + 1] * a) * b)
        seen = np.round(horizon - (np.maximum(ground, 0) - eye) / away * per_radian).astype(int)
        haze = 1 - np.exp(-away / 4000)
        paint = color[row, column] * (1 - haze) + np.array(HAZE) * haze
        for x in np.flatnonzero(seen < lowest):
            view[max(0, seen[x]):lowest[x], x] = paint[x]
        lowest = np.minimum(lowest, np.maximum(seen, 0))
        away *= 1.005
        away += .05
    return picture(view)


def sheet(program, seed, x, z, snow_from):
    tiles = [from_above(heights(program, seed, x, z, width, SIDE), width, snow_from) for width in WIDTHS]
    tiles.append(from_the_ground(heights(program, seed, x, z, 6000, 1500), 6000, snow_from))
    row = Image.new("RGB", (sum(tile.width + 6 for tile in tiles), SIDE), "white")
    left = 0
    for tile, width in zip(tiles, [*WIDTHS, None]):
        pen = ImageDraw.Draw(tile)
        if width:
            pen.ellipse((SIDE / 2 - 4, SIDE / 2 - 4, SIDE / 2 + 4, SIDE / 2 + 4), outline="red", width=2)
            pen.text((6, 4), f"{width // 1000} km", fill="white", font_size=18)
        else:
            pen.text((6, 4), f"seed {seed}, north in the middle", fill="black", font_size=18)
        row.paste(tile, (left, 0))
        left += tile.width + 6
    return row


def main():
    options = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawTextHelpFormatter)
    options.add_argument("program")
    options.add_argument("output")
    options.add_argument("seeds", type=int, nargs="+")
    options.add_argument("--at", type=float, nargs=2, default=(0, 0), metavar=("X", "Z"),
                         help="metres from the start, to the east and to the south")
    options.add_argument("--snow", type=float, default=150, help="metres above the sea where snow begins")
    given = options.parse_args()
    rows = [sheet(given.program, seed, *given.at, given.snow) for seed in given.seeds]
    whole = Image.new("RGB", (rows[0].width, (SIDE + 6) * len(rows)), "white")
    for index, row in enumerate(rows):
        whole.paste(row, (0, index * (SIDE + 6)))
    whole.save(given.output)


if __name__ == "__main__":
    main()
