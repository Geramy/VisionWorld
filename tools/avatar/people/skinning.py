"""Which of our bones moves which point of the MakeHuman mesh."""
import json
import re

import numpy as np

FINGERS = {"1": "Thumb", "2": "Index", "3": "Middle", "4": "Ring", "5": "Little"}
BONES_PER_POINT = 4
TRUNK = {"root": "hips", "spine05": "hips", "spine04": "spine", "spine03": "spine", "spine02": "chest",
         "spine01": "upperChest", "neck01": "neck", "neck02": "neck"}
LIMBS = {"pelvis": None, "breast": None, "clavicle": "Shoulder", "shoulder01": "Shoulder",
         "upperarm01": "UpperArm", "upperarm02": "UpperArm", "lowerarm01": "LowerArm",
         "lowerarm02": "LowerArmTwist", "wrist": "Hand", "upperleg01": "UpperLeg", "upperleg02": "UpperLeg",
         "lowerleg01": "LowerLeg", "lowerleg02": "LowerLeg", "foot": "Foot"}


def shares_of(bone):
    """Our bones for one of MakeHuman's, with the share of each."""
    if bone in TRUNK:
        return {TRUNK[bone]: 1.0}
    if bone == "neck03":
        return {"neck": 0.5, "head": 0.5}
    name, _, letter = bone.partition(".")
    side = {"L": "left", "R": "right"}.get(letter)
    if name == "pelvis":
        return {"hips": 1.0}
    if name == "breast":
        return {"upperChest": 0.6, "chest": 0.4}
    if side and name in LIMBS:
        return {side + LIMBS[name]: 1.0}
    if side and (found := re.fullmatch(r"metacarpal(\d)", name)):
        return {side + FINGERS[str(int(found[1]) + 1)] + "Metacarpal": 1.0}
    if side and (found := re.fullmatch(r"finger(\d)-(\d)", name)):
        parts = (("Metacarpal", "Proximal", "Distal") if found[1] == "1"
                 else ("Proximal", "Intermediate", "Distal"))
        return {side + FINGERS[found[1]] + parts[int(found[2]) - 1]: 1.0}
    if side and name.startswith("toe"):
        return {side + "Toes": 1.0}
    return {"head": 1.0}  # The muscles of the face, the jaw and the tongue.


def load_weights(sources, bones, points):
    """One row for each point, one column for each of `bones`."""
    column = {name: index for index, name in enumerate(bones)}
    weights = np.zeros((points, len(bones)))
    file = sources.data / "rigs/standard/weights.default.json"
    for bone, entries in json.loads(file.read_text(encoding="utf-8"))["weights"].items():
        if not entries:
            continue
        rows = np.array(entries)
        for name, share in shares_of(bone).items():
            np.add.at(weights, (rows[:, 0].astype(int), column[name]), rows[:, 1] * share)
    return limited(weights)


def limited(weights, most=BONES_PER_POINT):
    """Keeps the strongest few bones of each point, adding up to 1."""
    weakest = np.argsort(weights, axis=1)[:, :-most]
    weights = weights.copy()
    np.put_along_axis(weights, weakest, 0.0, axis=1)
    weights[weights < 0.004] = 0.0
    return weights / weights.sum(axis=1, keepdims=True)
