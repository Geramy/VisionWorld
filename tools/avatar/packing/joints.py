"""What a body needs at its joints so that it does not shrink where it bends: one shape for
each joint and direction, worked out from the points and their weights. A point that hangs on
two bones comes nearer to the joint when they turn. Here it is turned without that, as if it
hung on a screw ("dual quaternions"), and the difference is taken back to the rest pose.

Raised arms have no shape: they would bulge at the sides. JointShapes.hpp in VWClientCore
knows how much of each shape a pose needs. Change both together."""
from math import asin, atan2, cos, pi, radians, sin

import numpy as np

from sheets import sheet_angles

X, Y, Z = np.eye(3)
# Every shape is worked out for joints that turn this far, in radians.
TURNED = pi / 2
MOST = radians(130)  # Farther bends get no more. Flesh overlaps there.
SMALLEST, LARGEST = 0.0005, 0.06  # Metres. Near the axis a shape could get as large as it likes.


def turn(axis, angle):
    return np.array([cos(angle / 2), *(axis * sin(angle / 2))])


def times(a, b):
    """Products of quaternions, w first."""
    (w, x, y, z), (W, X, Y, Z) = np.moveaxis(a, -1, 0), np.moveaxis(b, -1, 0)
    return np.stack([w * W - x * X - y * Y - z * Z, w * X + x * W + y * Z - z * Y,
                     w * Y - x * Z + y * W + z * X, w * Z + x * Y - y * X + z * W], axis=-1)


def matrix(turned):
    return np.stack([times(times(turned, np.array([0, *axis])), turned * (1, -1, -1, -1))[1:]
                     for axis in np.eye(3)], axis=1)


def bends(name):
    """The bones that turn for a shape, and how."""
    if name == "bothSeat":
        return bends("leftSeat") | bends("rightSeat")
    side, joint = ("left", name[4:]) if name.startswith("left") else ("right", name[5:])
    way = 1 if side == "left" else -1
    bone, axis, sign = {"Elbow": ("LowerArm", Y, -way), "ArmDown": ("UpperArm", Z, -way),
                        "ArmForward": ("UpperArm", Y, -way), "Knee": ("LowerLeg", X, 1),
                        "Seat": ("UpperLeg", X, -1), "LegBack": ("UpperLeg", X, 1)}[joint]
    return {side + bone: turn(axis, sign * TURNED)}


def growth(angle):
    """How much of a shape a joint needs that is turned this far. A point in the middle of
    two bones comes nearer to the joint by the cosine of half the angle."""
    bent = min(max(angle, 0.0), MOST)
    return (1 / cos(bent / 2) - 1) / (1 / cos(TURNED / 2) - 1)


def shares(turns):
    """How much of each shape a pose needs, from how bones are turned against their parents:
    quaternions by the names of the bones, w first."""
    found = {}
    for side, way in (("left", 1), ("right", -1)):
        def points(bone, along):
            return matrix(np.array(turns.get(side + bone, (1, 0, 0, 0)), float)) @ along

        arm, fore = points("UpperArm", X * way), points("LowerArm", X * way)
        thigh, shin = points("UpperLeg", -Y), points("LowerLeg", -Y)
        # A leg that is raised to the side points neither to the front nor back.
        aside = np.hypot(thigh[0], thigh[2])
        forward = atan2(aside, -thigh[1]) * thigh[2] / max(aside, 1e-6)
        for name, angle in (("Elbow", atan2(np.hypot(fore[1], fore[2]), fore[0] * way)),
                            ("ArmDown", asin(np.clip(-arm[1], -1, 1))), ("ArmForward", asin(np.clip(arm[2], -1, 1))),
                            ("Knee", atan2(-shin[2], -shin[1])), ("Seat", forward), ("LegBack", -forward)):
            found[side + name] = growth(angle)
    both = min(found["leftSeat"], found["rightSeat"])
    return found | {"leftSeat": found["leftSeat"] - both, "rightSeat": found["rightSeat"] - both, "bothSeat": both}


class Joints:
    """`places` are those of the bones at rest, with the helpers of a skirt if there are any."""

    def __init__(self, definition, places):
        self.definition, self.places = definition, places
        self.names = list(definition.bones)
        self.has_skirt = len(places) > len(self.names)
        self.poses = {name: self._placed(bends(name)) for name in definition.joint_shapes}

    def _placed(self, turns):
        """How each bone is turned, and where the middle of the body has gone with it."""
        turned, spots = {}, {}
        for number, name in enumerate(self.names):
            parent = self.definition.bones[name]["parent"]
            if parent is None:
                turned[name], spots[name] = turn(X, 0), self.places[number]
                continue
            step = self.places[number] - self.places[self.names.index(parent)]
            spots[name] = spots[parent] + matrix(turned[parent]) @ step
            turned[name] = times(turned[parent], turns.get(name, turn(X, 0)))
        every, where = [turned[name] for name in self.names], [spots[name] for name in self.names]
        if self.has_skirt:
            sheets = [turn(X, -angle) for angle in self._sheets(turned)]
            top, knees = self.places[len(self.names)], self.places[len(self.names) + 2]
            every += sheets
            where += [top, top, *(top + matrix(sheet) @ (knees - top) for sheet in sheets[:2])]
        turns, where = np.array(every), np.array(where)
        shifts = where - np.einsum("bij,bj->bi", np.array([matrix(own) for own in turns]), self.places)
        return turns, shifts

    def _sheets(self, turned):
        def forward(bone):
            for side in ("left", "right"):
                down = matrix(turned[side + bone]) @ -Y
                yield np.arctan2(down[2], -down[1])

        return sheet_angles(tuple(forward("UpperLeg")), tuple(forward("LowerLeg")), self.definition["skirt"])

    def shapes(self, points, bones, weights):
        """How far each shape moves each point at rest."""
        return {name: self._shape(points, bones, weights, *pose) for name, pose in self.poses.items()}

    def _shape(self, points, bones, weights, turns, shifts):
        matrices = np.array([matrix(own) for own in turns])
        together = np.einsum("pk,pkij->pij", weights, matrices[bones])
        bent = np.einsum("pij,pj->pi", together, points) + np.einsum("pk,pki->pi", weights, shifts[bones])
        # No joint is turned by more than half a turn, so w is never below 0 and the sides fit.
        halves = times(np.hstack([np.zeros((len(shifts), 1)), shifts]), turns) / 2
        real, dual = (np.einsum("pk,pki->pi", weights, own[bones]) for own in (turns, halves))
        size = np.linalg.norm(real, axis=1, keepdims=True)
        real, dual = real / size, dual / size
        back, flat = real * (1, -1, -1, -1), np.hstack([np.zeros((len(points), 1)), points])
        kept = (times(times(real, flat), back) + 2 * times(dual, back))[:, 1:]
        offsets = np.linalg.solve(together, (kept - bent)[:, :, None])[:, :, 0]
        sizes = np.linalg.norm(offsets, axis=1, keepdims=True)
        offsets *= np.minimum(1, LARGEST / np.maximum(sizes, 1e-9))
        return np.where(sizes < SMALLEST, 0.0, offsets)
