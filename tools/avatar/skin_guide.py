#!/usr/bin/env python3
"""Draws what goes with the template for painted skins:
  python3 tools/avatar/skin_guide.py <projects/VWClient/resources/skins>
guide.png has lines and names, to lay over the picture while painting. left_out.png is white where
the pictures of people's own skin stay empty: where nothing is seen, where everybody wears
underwear, and where the head shows the face a second time. Needs numpy and Pillow.
"""
import sys
from pathlib import Path

import numpy as np
from PIL import Image, ImageDraw, ImageFilter

from label_pictures import font
from skin_places import Places
from skin_template import LAYOUT, patches

SIDE = 2048
LEFT_OUT_SIDE = 1024
# So much around everything that is seen is kept, as points beside a seam mix.
AROUND = 21
EDGE, GRID, MIDDLE, INK, HALO = (20, 60, 120, 255), (20, 60, 120, 90), (200, 40, 30, 200), (10, 24, 48, 255), (255, 255, 255, 230)
FACE_BOTTOM = 0.497
# In metres: between which heights, and how far from the middle.
COVERED = ((0.765, 0.985, 0.25), (1.215, 1.345, 0.185))

FRONT, BACK, UP, DOWN = (0, 0, 1), (0, 0, -1), (0, 1, 0), (0, -1, 0)
# Those of the face are written into the upper half, all others into the lower one.
ON_FACE = (("Forehead", (0, 1.692, 0.13)), ("Right eye", (-0.031, 1.6225, 0.12)), ("Left eye", (0.031, 1.6225, 0.12)),
           ("Nose", (0, 1.606, 0.15)), ("Mouth", (0, 1.552, 0.14)), ("Chin", (0, 1.535, 0.13)),
           ("Right cheek", (-0.052, 1.585, 0.1)), ("Left cheek", (0.052, 1.585, 0.1)),
           ("Right ear", (-0.076, 1.585, 0.03)), ("Left ear", (0.076, 1.585, 0.03)))
ON_BODY = (("Neck", (0, 1.5, 0.08), FRONT), ("Chest", (0, 1.37, 0.12), FRONT), ("Belly", (0, 1.1, 0.12), FRONT),
           ("Back", (-0.07, 1.17, -0.1), BACK), ("Back", (0.07, 1.17, -0.1), BACK),
           ("Right arm", (-0.42, 1.43, 0), FRONT), ("Left arm", (0.42, 1.43, 0), FRONT),
           ("Back of the head", (-0.05, 1.67, -0.06), BACK), ("Back of the head", (0.05, 1.67, -0.06), BACK),
           ("Top of the head", (0, 1.75, 0.03), UP),
           ("Right palm", (-0.76, 1.38, 0.02), DOWN), ("Right hand", (-0.76, 1.4, 0.02), UP),
           ("Left palm", (0.76, 1.38, 0.02), DOWN), ("Left hand", (0.76, 1.4, 0.02), UP),
           ("Right knee", (-0.1, 0.47, 0.05), FRONT), ("Left knee", (0.1, 0.47, 0.05), FRONT),
           ("Calf", (-0.1, 0.3, -0.08), BACK), ("Calf", (0.1, 0.3, -0.08), BACK),
           ("Right foot", (-0.1, 0.08, 0.02), UP), ("Right sole", (-0.1, 0.0, 0.11), DOWN),
           ("Left foot", (0.1, 0.08, 0.02), UP), ("Left sole", (0.1, 0.0, 0.11), DOWN))


def cover(places):
    height, aside = places.at[..., 1], np.abs(places.at[..., 0])
    with np.errstate(invalid="ignore"):
        return np.any([(height > low) & (height < high) & (aside < far) for low, high, far in COVERED], 0)


def second_face(side):
    """Where the part of the head shows the face, but for its edge."""
    grid, (left, top, right, bottom) = LAYOUT["grid"], LAYOUT["face"]["from"]
    head = next(patch for patch in patches() if patch.part == "head")
    corners = [head.place(u / grid, v / grid) for u, v in ((left + 3, top + 3), (right - 3, bottom - 3))]
    (x0, x1), (y0, y1) = (sorted(int(corner[axis] * side) for corner in corners) for axis in (0, 1))
    shape = np.zeros((side, side), bool)
    shape[y0:y1, x0:x1] = True
    return shape


def left_out(places):
    seen = places.is_skin & ~second_face(places.side)
    grown = np.asarray(Image.fromarray(seen).convert("L").filter(ImageFilter.MaxFilter(AROUND))) > 0
    picture = Image.fromarray(~grown | second_face(places.side) | cover(places))
    return picture.convert("L").resize((LEFT_OUT_SIDE, LEFT_OUT_SIDE), Image.Resampling.BOX)


def lines(values, step, width):
    """Where `values` pass a multiple of `step`, as wide on the picture everywhere."""
    steep = np.hypot(*np.gradient(values))
    away = np.abs((values / step + 0.5) % 1 - 0.5) * step
    return (away < steep * width / 2) & (steep < step / 2)


def edges(shape, width):
    grown = Image.fromarray(shape.astype(np.uint8) * 255).filter(ImageFilter.MaxFilter(width))
    return (np.asarray(grown) > 0) & ~shape


def guide(places):
    picture = np.zeros((places.side, places.side, 4), np.uint8)
    half = int(FACE_BOTTOM * places.side)
    across, height = places.at[..., 0], places.at[..., 1]
    with np.errstate(invalid="ignore"):
        for rows, step in ((slice(0, half), 0.02), (slice(half, None), 0.1)):
            for values in (across, height):
                picture[rows][lines(values[rows], step, 2)] = GRID
            picture[rows][lines(across[rows], 10, 4)] = MIDDLE
        covered = cover(places)
        stripes = np.add(*np.indices(covered.shape)) // 8 % 3 == 0
        picture[covered & stripes] = GRID
        picture[edges(covered, 5) & places.is_skin] = EDGE
    picture[edges(places.is_skin, 5)] = EDGE
    picture[edges(second_face(places.side), 3)] = EDGE
    sheet = Image.fromarray(picture, "RGBA")
    draw = ImageDraw.Draw(sheet)
    draw.line((0, half + 8, places.side, half + 8), fill=EDGE, width=3)

    def write(text, at, size, anchor="mm"):
        draw.text(at, text, font=font(size), fill=INK, stroke_width=4, stroke_fill=HALO, anchor=anchor)

    for name, place in ON_FACE:
        x, y = places.nearest(place, bottom=FACE_BOTTOM)
        write(name, (min(max(x, 90), places.side - 90), y), 30)
    for name, place, up in ON_BODY:
        write(name, places.nearest(place, up, top=FACE_BOTTOM), 22)
    for name, place in (("Underwear", (0, 0.9, 0.12)), ("Underwear", (0, 1.28, 0.12))):
        write(name, places.nearest(place, FRONT, top=FACE_BOTTOM), 22)
    write("Behind the eyelids", (100, 1310), 20)
    write("Inside of the mouth", (1090, 1975), 20, "lm")
    write("The face is above", (1484, 1330), 22)
    write("Face: one square is 2 cm. Below: 10 cm.", (1090, 2025), 20, "lm")
    return sheet


def main():
    folder = Path(sys.argv[1])
    folder.mkdir(parents=True, exist_ok=True)
    places = Places(SIDE)
    guide(places).save(folder / "guide.png", optimize=True)
    left_out(places).save(folder / "left_out.png", optimize=True)


if __name__ == "__main__":
    main()
