"""Skirts hang on four helper bones that are worked out from the legs. A sheet in front goes
with the leg that is further in front, and one behind with the leg that is further behind.
At the sides, the cloth goes with the leg of that side. So it always lies around both legs.
The app does the same in VWClientCore/Body/SkirtBones.cpp."""
from math import atan2, hypot, sqrt

import numpy as np
from mathutils import Matrix, Vector

from definition import Definition

from .hanging import smooth

SKIRT = Definition()["skirt"]
HELPERS = [helper["name"] for helper in Definition()["helpers"]]
SIDES = ("left", "right")
# The knee bends the cloth over this far up and down, in metres, and only where the skirt
# reaches this far below it.
BEND, BELOW_KNEE = 0.12, 0.15
BANDS, BAND = 25, 0.04  # How finely the form of the skirt is measured from top to bottom.


def middles(places):
    """Where the helpers are at rest: between the two legs."""
    hips, knees = ((places["left" + bone] + places["right" + bone]) / 2 for bone in ("UpperLeg", "LowerLeg"))
    return dict(zip(HELPERS, (hips, hips, knees, knees)))


def larger(a, b):
    """The larger of two angles and a little more, without a jump when the other one takes the lead."""
    return (a + b + sqrt((1 + SKIRT["lead"]) * (a - b) ** 2 + SKIRT["softness"] ** 2)) / 2


def placed_helpers(placed, rests):
    """Where the helpers are and how they are turned, from the same of the other bones."""
    spot, hips = placed["hips"]
    rest = middles(rests)

    def forward(bone):
        """How far each leg points to the front, against the hips. One that is raised to the
        side points nowhere, or it would jump between front and back."""
        for side in SIDES:
            down = hips.transposed() @ placed[side + bone][1] @ Vector((0, -1, 0))
            aside = hypot(down.x, down.z)
            yield atan2(aside, -down.y) * down.z / max(aside, 1e-6)

    thighs, shins = tuple(forward("UpperLeg")), tuple(forward("LowerLeg"))
    front, behind = larger(*thighs), -larger(*(-angle for angle in thighs))
    angles = (front, behind, min(larger(*shins), front), min(-larger(*(-angle for angle in shins)), behind))
    turns = [hips @ Matrix.Rotation(-angle, 3, "X") for angle in angles]
    top = spot + hips @ (rest[HELPERS[0]] - rests["hips"])
    down = rest[HELPERS[2]] - rest[HELPERS[0]]
    spots = (top, top, top + turns[0] @ down, top + turns[1] @ down)
    return dict(zip(HELPERS, zip(spots, turns)))


def outline(points):
    """Half of the width, half of the depth and the middle of a skirt, at the height of each point."""
    heights = np.linspace(points[:, 1].min(), points[:, 1].max(), BANDS)
    found = []
    for height in heights:
        away = np.abs(points[:, 1] - height)
        band = points[away <= max(BAND, np.partition(away, 8)[8])]
        low, high = band[:, 2].min(), band[:, 2].max()
        found.append((np.abs(band[:, 0]).max(), (high - low) / 2, (high + low) / 2))
    return (np.interp(points[:, 1], heights, column) for column in np.transpose(found))


def skirt_weights(person, points, weights):
    """Weights for all bones and the helpers. Above the hips the old ones stay."""
    names, bones = person.names, person.bones
    hip, knee = bones["leftUpperLeg"], bones["leftLowerLeg"]
    wide, deep, middle = outline(points)
    side = np.arctan2(np.abs(points[:, 0]) / wide, np.abs(points[:, 2] - middle) / deep) / (np.pi / 2)
    long = np.clip((knee[1] - points[:, 1].min()) / BELOW_KNEE, 0, 1)
    low = long * smooth((knee[1] + BEND - points[:, 1]) / (2 * BEND))
    front, left = points[:, 2] > middle, points[:, 0] > 0
    hanging = np.zeros_like(weights)
    for upper, lower, where, share in ((*HELPERS[0::2], front, 1 - side), (*HELPERS[1::2], ~front, 1 - side),
                                       ("leftUpperLeg", "leftLowerLeg", left, side),
                                       ("rightUpperLeg", "rightLowerLeg", ~left, side)):
        hanging[:, names.index(upper)] = share * (1 - low) * where
        hanging[:, names.index(lower)] = share * low * where
    loose = smooth((hip[1] + 0.06 - points[:, 1]) / 0.22)[:, None]
    return weights * (1 - loose) + hanging * loose
