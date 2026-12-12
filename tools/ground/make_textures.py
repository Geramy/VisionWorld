#!/usr/bin/env python3
"""Paints the textures of the ground for the app. Everything in them comes from these
scripts; no picture from elsewhere is used.

Needs Xcode, and numpy and pillow:
  python3 -m venv <folder> && <folder>/bin/pip install numpy pillow
  <folder>/bin/python tools/ground/make_textures.py
"""
import argparse
from pathlib import Path

import numpy as np

import grounds
from patterns import blur
from texture_file import halve, write_texture

# In the order of VWGround in ShaderTypes.h.
KINDS = [grounds.grass, grounds.wide, grounds.soil, grounds.rock, grounds.sand, grounds.snow]
OUTPUT = Path(__file__).parents[2] / "projects/VWClient/resources/textures"
MEAN = 0.25


def hollow_shade(surface):
    """Light that does not reach between blades and stones."""
    shade = np.ones_like(surface.height)
    for pixels, strength in ((3, 0.5), (10, 0.5), (32, 0.35)):
        depth = (blur(surface.height, pixels) - surface.height) / (pixels * surface.metres / surface.height.shape[0])
        shade *= np.exp(-strength * np.clip(depth, -0.5, 2.5))
    return shade


def finish(surface):
    """Colour and slopes, ready to store."""
    color = surface.color * hollow_shade(surface)[..., None]
    # Wide light and dark places would show how the tile repeats.
    brightness = color.mean(axis=2)
    wide = blur(brightness, surface.height.shape[0] / 12)
    color = color * (brightness.mean() / wide)[..., None] ** 0.7
    # The app multiplies its own colour with this, so on average it must do nothing.
    color = color * (MEAN / color.mean(axis=(0, 1)))
    normal = np.stack([-surface.slope_x, -surface.slope_y, np.ones_like(surface.slope_x)], axis=2)
    normal /= np.linalg.norm(normal, axis=2, keepdims=True)
    normal = normal[..., :2] - normal[..., :2].mean(axis=(0, 1))
    return halve(np.clip(color, 0.0, 1.0)), halve(normal)


def main():
    parser = argparse.ArgumentParser(description=__doc__.splitlines()[0])
    parser.add_argument("--output", type=Path, default=OUTPUT)
    parser.add_argument("--pictures", type=Path, help="also save PNG pictures here")
    options = parser.parse_args()
    options.output.mkdir(parents=True, exist_ok=True)
    colors, normals = [], []
    for kind in KINDS:
        color, normal = finish(kind())
        colors.append(color)
        normals.append(normal)
        print(f"{kind.__name__}: mean {color.mean(axis=(0, 1)).round(3)}, "
              f"slopes deviate {normal.std(axis=(0, 1)).round(3)}")
    write_texture(options.output / "ground-color.ktx", colors, "color", options.pictures)
    write_texture(options.output / "ground-slope.ktx", normals, "slope", options.pictures)


if __name__ == "__main__":
    main()
