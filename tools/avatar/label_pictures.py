#!/usr/bin/env python3
"""Writes names on the raw pictures of the guides and saves them for docs/avatar:
  python3 tools/avatar/label_pictures.py <raw folder> <docs/avatar/pictures>
The raw pictures come from take_pictures.py with "guides". Needs Pillow.
"""
import json
import sys
from pathlib import Path

from PIL import Image, ImageDraw, ImageFont

from definition import Definition

PAPER, INK, DOT, LINE = (244, 246, 248), (24, 32, 44), (214, 66, 40), (96, 110, 128)
HALO = (255, 255, 255)
ROW = 22
FONTS = ("/System/Library/Fonts/Helvetica.ttc", "DejaVuSans.ttf", "arial.ttf")
SHAPE_SIZE, SHAPES_IN_ROW = (150, 164), 6

ON_THE_HEAD = ("head_top", "forehead", "face", "left_ear", "right_ear", "mouth", "neck", "name_tag")
BEHIND = ("upper_back", "lower_back", "waist_back", "seat")


def font(size):
    for name in FONTS:
        try:
            return ImageFont.truetype(name, size)
        except OSError:
            continue
    return ImageFont.load_default(size)


def spread(heights, low, high):
    """Moves labels apart so that none covers another, and keeps their order."""
    placed = []
    for height in heights:
        placed.append(max(height, placed[-1] + ROW if placed else low))
    for index in range(len(placed) - 1, -1, -1):
        placed[index] = min(placed[index], high - ROW * (len(placed) - 1 - index))
    return placed


def with_labels(picture, places, margin):
    """Names in the margins, each with a line to its dot."""
    wide, high = picture.size
    sheet = Image.new("RGB", (wide + 2 * margin, high), PAPER)
    sheet.paste(picture, (margin, 0))
    draw, text = ImageDraw.Draw(sheet), font(15)
    for side in (-1, 1):
        mine = sorted(((name, x, y) for name, (x, y) in places.items() if (x - wide / 2 > 0.5) == (side > 0)),
                      key=lambda place: (round(place[2] / 12), -side * place[1]))
        for (name, x, y), row in zip(mine, spread([place[2] for place in mine], ROW, high - ROW)):
            length = draw.textlength(name, font=text)
            edge = margin - 10 if side < 0 else margin + wide + 10
            start = edge - length if side < 0 else edge
            for color, width in ((HALO, 3), (LINE, 1)):
                draw.line((edge + side * -4, row, margin + x, y), fill=color, width=width)
            draw.text((start, row - 9), name, font=text, fill=INK)
    for x, y in places.values():
        draw.ellipse((margin + x - 5, y - 5, margin + x + 5, y + 5), fill=DOT, outline=HALO, width=2)
    return sheet


def with_bones(picture, bones, definition, names):
    """Lines from each joint to its parent."""
    picture = picture.convert("RGB")
    draw = ImageDraw.Draw(picture)
    for color, width in ((HALO, 5), (INK, 2)):
        for name in names:
            parent = definition.bones[name]["parent"]
            if parent in names:
                draw.line((*bones[parent], *bones[name]), fill=color, width=width)
    return picture


def cut(picture, places, box):
    left, top, right, bottom = box
    return picture.crop(box), {name: (x - left, y - top) for name, (x, y) in places.items()
                               if left <= x <= right and top <= y <= bottom}


def beside(*pictures):
    sheet = Image.new("RGB", (sum(p.width for p in pictures) + 12 * (len(pictures) - 1), max(p.height for p in pictures)), PAPER)
    x = 0
    for picture in pictures:
        sheet.paste(picture, (x, 0))
        x += picture.width + 12
    return sheet


def shape_sheet(raw, shapes):
    text, small = font(13), font(12)
    wide, high = SHAPE_SIZE
    rows = -(-(len(shapes) + 1) // SHAPES_IN_ROW)
    sheet = Image.new("RGB", (SHAPES_IN_ROW * (wide + 8), rows * (high + 30)), PAPER)
    draw = ImageDraw.Draw(sheet)
    for index, shape in enumerate([{"name": "rest", "rough": False}, *shapes]):
        x, y = (index % SHAPES_IN_ROW) * (wide + 8), (index // SHAPES_IN_ROW) * (high + 30)
        sheet.paste(Image.open(raw / f"shape-{shape['name']}.png").convert("RGB").resize(SHAPE_SIZE, Image.LANCZOS), (x, y))
        draw.text((x + 2, y + high + 4), shape["name"], font=text, fill=INK)
        if shape["rough"]:
            draw.rectangle((x + wide - 46, y + 4, x + wide - 4, y + 22), fill=DOT)
            draw.text((x + wide - 41, y + 6), "rough", font=small, fill=HALO)
    return sheet


def main():
    raw, folder = Path(sys.argv[1]), Path(sys.argv[2])
    folder.mkdir(parents=True, exist_ok=True)
    definition = Definition()
    notes = json.loads((raw / "notes.json").read_text(encoding="utf-8"))

    def save(name, picture):
        picture.convert("RGB").save(folder / f"{name}.jpg", quality=82, optimize=True)

    def raw_picture(name):
        return Image.open(raw / f"{name}.png").convert("RGB")

    def points(view, names):
        return {name: tuple(notes[view]["points"][name]) for name in names}

    hand = [name for name in definition.points if name.startswith("left_") and
            name.endswith(("_tip", "ring_finger", "left_hand", "left_wrist"))]
    fingers = [name for name in definition.points if name.endswith(("_tip", "ring_finger"))]
    front = [name for name in definition.points if name not in (*ON_THE_HEAD, *BEHIND, *fingers)]
    save("points-front", with_labels(raw_picture("front"), points("front", front), 150))
    save("points-back", with_labels(raw_picture("back"), points("back", BEHIND), 150))
    head = [name for name in ON_THE_HEAD if name != "name_tag"]
    save("points-head", beside(with_labels(raw_picture("head-front"), points("head-front", head), 90),
                               with_labels(raw_picture("head-side"),
                                           points("head-side", [name for name in head if name != "right_ear"]), 90)))
    save("points-hand", with_labels(*cut(raw_picture("hand"), points("hand", hand), (0, 180, 900, 820)), 130))

    body = [name for name, bone in definition.bones.items() if not bone["part"].endswith("Hand") and name != "jaw"
            and not name.endswith("Eye")] + ["leftHand", "rightHand"]
    at = {name: tuple(place) for name, place in notes["front"]["bones"].items() if name in body}
    save("bones-body", with_labels(with_bones(raw_picture("front"), at, definition, body), at, 160))
    joints = ["leftLowerArmTwist", "leftHand"] + [name for name, bone in definition.bones.items()
                                                  if bone["part"] == "leftHand" and name != "leftHand"]
    at = {name: tuple(notes["hand"]["bones"][name]) for name in joints}
    save("bones-hand", with_labels(*cut(with_bones(raw_picture("hand"), at, definition, joints), at, (0, 180, 900, 820)), 190))

    save("poses", beside(*(raw_picture(name) for name in ("arms_up", "sitting", "step", "fists"))))
    regions = {"eyes": ("eyes",), "brows-cheeks-nose": ("brows", "cheeks", "nose"), "jaw-tongue": ("jaw", "tongue"), "mouth": ("mouth",)}
    for name, wanted in regions.items():
        save(f"shapes-{name}", shape_sheet(raw, [shape for shape in definition["faceShapes"] if shape["region"] in wanted]))


if __name__ == "__main__":
    main()
