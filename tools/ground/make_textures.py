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
# The colors of each ground lie nearly on one line of hues. The same two are in GroundTexture.h.
GREENS, BROWNS = np.array((-0.31, 0.81, -0.50)), np.array((-0.65, -0.10, 0.75))


def hollow_shade(surface):
    """Light that does not reach between blades and stones."""
    shade = np.ones_like(surface.height)
    for pixels, strength in ((3, 0.5), (10, 0.5), (32, 0.35)):
        depth = (blur(surface.height, pixels) - surface.height) / (pixels * surface.metres / surface.height.shape[0])
        shade *= np.exp(-strength * np.clip(depth, -0.5, 2.5))
    return shade


def finish(surface, hues):
    """Slopes, brightness and hue, ready to store."""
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
    color, normal = halve(np.clip(color, 0.0, 1.0)), halve(normal)
    brightness = color.mean(axis=2)
    hue = (color - brightness[..., None]) @ hues / (hues @ hues)
    return np.dstack([normal[..., 0], brightness, hue, normal[..., 1]])


def main():
    parser = argparse.ArgumentParser(description=__doc__.splitlines()[0])
    parser.add_argument("--output", type=Path, default=OUTPUT)
    parser.add_argument("--pictures", type=Path, help="also save PNG pictures here")
    options = parser.parse_args()
    options.output.mkdir(parents=True, exist_ok=True)
    layers = []
    for kind in KINDS:
        layers.append(finish(kind(), GREENS if kind in (grounds.grass, grounds.wide) else BROWNS))
        print(f"{kind.__name__}: mean {layers[-1].mean(axis=(0, 1)).round(3)}, "
              f"deviates {layers[-1].std(axis=(0, 1)).round(3)}")
    write_texture(options.output / "ground-detail.ktx", layers, "detail", options.pictures)


if __name__ == "__main__":
    main()
