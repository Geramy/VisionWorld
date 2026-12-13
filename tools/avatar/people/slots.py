"""Where each part of a person belongs among the lookSlots of skeleton.json, and what color
it has there. The app turns a wished color into a tint with it."""
import json
from pathlib import Path

import numpy as np

from .colors import pieces
from .pictures import average

CLOTHES = json.loads(Path(__file__).with_name("slots.json").read_text(encoding="utf-8"))
PARTS = {"Head": "skin", "Body": "skin", "Eyes": "eyes", "Brows": "eyebrows", "Lashes": "eyebrows", "Hair": "hair",
         "Beard": "beard", "Hat": "hat", "Glasses": "glasses"}


def slots_of(names, wishes):
    """The slot of each part, or nothing for what has none, such as teeth."""
    worn = {part: CLOTHES[piece] for part, piece in pieces(wishes).items() if part not in PARTS}
    return [PARTS.get(name) or worn.get(name, "") for name in names]


def color_of_face(head, pixels, landmarks):
    """The skin between eyes and mouth, as light. Hair darkens the rest of the head."""
    at = {name: head.points[head.numbers == landmarks[name]["point"]][0]
          for name in ("left_eye_bottom", "left_mouth_corner", "left_eye_outer")}
    places = head.points
    is_cheek = ((places[:, 1] < at["left_eye_bottom"][1] - 0.01) & (places[:, 1] > at["left_mouth_corner"][1]) &
                (np.abs(places[:, 0]) > at["left_mouth_corner"][0]) & (places[:, 2] > at["left_eye_outer"][2] - 0.03))
    uvs = np.array([uv for face in head.faces for point, uv in face if is_cheek[point]])
    high, wide = pixels.shape[:2]
    found = pixels[(head.uvs[uvs, 1] * high).astype(int) % high, (head.uvs[uvs, 0] * wide).astype(int) % wide, :3]
    return (found ** 2.2).mean(axis=0)


def colors_of(parts, slots, pictures, pixels, landmarks):
    """The color of each slot without a tint, as light: red, green and blue."""
    found = {}
    for part, slot in zip(parts, slots):
        if slot == "skin" and part.name == "Head" and part.name in pixels:
            found[slot] = color_of_face(part, pixels[part.name], landmarks)
        elif slot not in ("", "skin", "eyes"):  # A tint on an eye would color the white too.
            picture = pictures.made.get(part.name)
            usual = average(picture) if picture else np.array(part.material.color)
            found.setdefault(slot, np.asarray(usual, float) ** 2.2)
    return found
