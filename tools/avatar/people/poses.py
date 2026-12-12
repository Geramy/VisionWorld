"""Poses and faces that show whether a body holds together. Runs inside Blender."""
from mathutils import Quaternion

from .posing import STANDING, turn


def both(part, axis, degrees):
    """The same turn on both sides: what is sideways on one side is mirrored on the other."""
    x, y, z = axis
    return {"left" + part: turn(axis, degrees), "right" + part: turn((x, -y, -z), degrees)}


FIST = {}
for _finger in ("Index", "Middle", "Ring", "Little"):
    for _part, _degrees in (("Proximal", 75), ("Intermediate", 95), ("Distal", 55)):
        FIST |= both(_finger + _part, (0, 0, 1), -_degrees)
FIST |= both("ThumbMetacarpal", (0, 1, 0), 10) | both("ThumbProximal", (0, 1, -1), 25) | both("ThumbDistal", (0, 1, -1), 45)

SITTING = (both("UpperLeg", (1, 0, 0), -85) | both("LowerLeg", (1, 0, 0), 85)
           | {"leftUpperArm": turn((1, 0, 0), -25) @ turn((0, 0, 1), -70),
              "rightUpperArm": turn((1, 0, 0), -25) @ turn((0, 0, 1), 70)}
           | both("LowerArm", (0, 1, 0), -50))
POSES = {
    "standing": ({}, 0.0),
    "arms_up": ({"leftShoulder": turn((0, 0, 1), 18), "rightShoulder": turn((0, 0, 1), -18),
                 "leftUpperArm": turn((0, 0, 1), 60), "rightUpperArm": turn((0, 0, 1), -60),
                 "leftLowerArm": Quaternion(), "rightLowerArm": Quaternion()}, 0.0),
    "sitting": (SITTING, -0.42),
    "step": ({"leftUpperLeg": turn((1, 0, 0), -38), "leftLowerLeg": turn((1, 0, 0), 12),
              "rightUpperLeg": turn((1, 0, 0), 28), "rightLowerLeg": turn((1, 0, 0), 60),
              "rightFoot": turn((1, 0, 0), 15),
              "leftUpperArm": turn((1, 0, 0), 25) @ turn((0, 0, 1), -72),
              "rightUpperArm": turn((1, 0, 0), -25) @ turn((0, 0, 1), 72)}, -0.07),
    "head_turned": ({"neck": turn((0, 1, 0), 25), "head": turn((0, 1, 0), 40)}, 0.0),
    "fists": (FIST, 0.0),
}
FACES = {
    "rest": {},
    "smile": {"mouthSmileLeft": 0.9, "mouthSmileRight": 0.9, "cheekSquintLeft": 0.5, "cheekSquintRight": 0.5},
    "mouth_open": {"jawOpen": 1.0},
    "eyes_closed": {"eyeBlinkLeft": 1.0, "eyeBlinkRight": 1.0},
    "brows_up": {"browInnerUp": 1.0, "browOuterUpLeft": 1.0, "browOuterUpRight": 1.0},
    "oo": {"mouthPucker": 0.9, "jawOpen": 0.12, "mouthFunnel": 0.3},
}


def pose(name):
    """The turns of a pose, and how far the hips move up."""
    turns, hips = POSES[name]
    return {**STANDING, **turns}, hips
