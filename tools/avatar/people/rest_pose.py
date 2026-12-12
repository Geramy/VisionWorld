"""Puts a MakeHuman figure into the rest pose of the skeleton: arms out to the sides,
palms down, legs straight, feet forward."""
import json

import numpy as np

JOINTS = {"hips": "pelvis", "spine": "spine-4", "chest": "spine-2", "upperChest": "spine-1", "neck": "neck",
          "head": "head"}
SIDE_JOINTS = {"Eye": "eye", "Shoulder": "clavicle", "UpperArm": "shoulder", "LowerArm": "elbow", "Hand": "hand",
               "UpperLeg": "upper-leg", "LowerLeg": "knee", "Foot": "ankle", "Toes": "foot-1",
               "ThumbMetacarpal": "finger-1-1", "ThumbProximal": "finger-1-2", "ThumbDistal": "finger-1-3"}
for _number, _finger in enumerate(("Index", "Middle", "Ring", "Little"), 2):
    for _part, _bone in enumerate(("Proximal", "Intermediate", "Distal"), 1):
        SIDE_JOINTS[_finger + _bone] = f"finger-{_number}-{_part}"
# Where the jaw of the face unit jawOpen turns, as steps from the joint of the head
# towards the jaw and the mouth. Found by fitting a turn to the lower teeth.
JAW_STEPS = {"jaw": 0.2286, "mouth": 0.2044}
# The twisting half of the forearm begins here, between elbow and wrist.
TWIST_AT = 0.5


def unit(vector):
    return vector / np.linalg.norm(vector)


def shortest_turn(start, end):
    """The matrix that turns one direction into another without rolling."""
    start, end = unit(start), unit(end)
    axis, cosine = np.cross(start, end), start @ end
    cross = np.array([[0, -axis[2], axis[1]], [axis[2], 0, -axis[0]], [-axis[1], axis[0], 0]])
    return np.eye(3) + cross + cross @ cross / (1 + cosine)


def frame(forward, hint):
    """Axes as columns: `forward`, then the part of `hint` at a right angle to it."""
    first = unit(forward)
    second = unit(hint - first * (hint @ first))
    return np.column_stack([first, second, np.cross(first, second)])


class RestPose:
    def __init__(self, sources, bones):
        """`bones` are the records of the skeleton in their order."""
        self.bones = bones
        self.names = [bone["name"] for bone in bones]
        groups = json.loads((sources.data / "mesh_metadata/basemesh_vertex_groups.json").read_text())
        self.cubes = {name[6:]: np.arange(ranges[0][0], ranges[0][1] + 1)
                      for name, ranges in groups.items() if name.startswith("joint-")}

    def joints(self, points):
        """Where each bone begins in a figure, and the tips of the fingers and feet."""
        at = {cube: points[indices].mean(axis=0) for cube, indices in self.cubes.items()}
        found = {bone: at[cube] for bone, cube in JOINTS.items()}
        found["jaw"] = at["head"] + sum(step * (at[cube] - at["head"]) for cube, step in JAW_STEPS.items())
        for side, letter in (("left", "l"), ("right", "r")):
            for bone, cube in SIDE_JOINTS.items():
                found[side + bone] = at[f"{letter}-{cube}"]
            wrist, elbow = found[side + "Hand"], found[side + "LowerArm"]
            found[side + "LowerArmTwist"] = elbow + (wrist - elbow) * TWIST_AT
            for finger in ("Index", "Middle", "Ring", "Little"):
                found[f"{side}{finger}Metacarpal"] = wrist + (found[f"{side}{finger}Proximal"] - wrist) * 0.24
            for number, finger in enumerate(("Thumb", "Index", "Middle", "Ring", "Little"), 1):
                found[f"{side}{finger}Tip"] = at[f"{letter}-finger-{number}-4"]
            found[side + "FootTip"] = at[f"{letter}-foot-2"]
        return found

    def turns(self, joints):
        """How far every bone turns from the figure's pose, in the axes of the body."""
        turns = {}
        for bone in self.bones:
            name, parent = bone["name"], bone["parent"]
            turns[name] = self._turn(name, turns.get(parent, np.eye(3)), joints)
        return turns

    def _turn(self, name, parent, joints):
        side = "left" if name.startswith("left") else "right"
        out = np.array([1.0 if side == "left" else -1.0, 0, 0])
        part = name.removeprefix(side)

        def aim(end, target):
            now = parent @ (joints[side + end] - joints[name])
            return shortest_turn(now, np.asarray(target, float)) @ parent

        if part == "UpperArm":
            return aim("LowerArm", out)
        if part == "LowerArm":
            return aim("Hand", out)
        if part == "LowerArmTwist":
            # Half of the way to the hand, so that the skin does not wring at the wrist.
            return halfway(parent, self._hand(side, out, joints))
        if part == "Hand":
            return self._hand(side, out, joints)
        if part.startswith("Thumb"):
            after = {"Metacarpal": "ThumbProximal", "Proximal": "ThumbDistal", "Distal": "ThumbTip"}
            return aim(after[part[5:]], out + [0, 0, 1])
        for finger in ("Index", "Middle", "Ring", "Little"):
            if part.startswith(finger) and part != finger + "Metacarpal":
                after = {"Proximal": "Intermediate", "Intermediate": "Distal", "Distal": "Tip"}
                return aim(finger + after[part[len(finger):]], out)
        if part in ("UpperLeg", "LowerLeg"):
            end = "LowerLeg" if part == "UpperLeg" else "Foot"
            now = joints[side + end] - joints[name]
            return aim(end, [0, now[1], now[2]])
        if part == "Foot":
            now = joints[side + "Toes"] - joints[name]
            yaw = np.arctan2(now[0], now[2])
            return np.array([[np.cos(yaw), 0, -np.sin(yaw)], [0, 1, 0], [np.sin(yaw), 0, np.cos(yaw)]])
        return parent

    @staticmethod
    def _hand(side, out, joints):
        along = joints[side + "MiddleProximal"] - joints[side + "Hand"]
        thumbwards = joints[side + "IndexProximal"] - joints[side + "LittleProximal"]
        return frame(out, np.array([0, 0, 1.0])) @ frame(along, thumbwards).T

    def of(self, points):
        """What it takes to put this figure, and all it wears, into the rest pose."""
        joints = self.joints(points)
        turns = self.turns(joints)
        moved = {}
        for bone in self.bones:
            name, parent = bone["name"], bone["parent"]
            moved[name] = (joints[name] if parent is None
                           else moved[parent] + turns[parent] @ (joints[name] - joints[parent]))
        return Posing(self.names, joints, turns, moved)


class Posing:
    """Moves points from a figure's own pose into the rest pose, in metres with the
    feet on the ground and the hips in the middle."""

    def __init__(self, names, joints, turns, moved):
        self.names, self.joints, self.turns, self.moved = names, joints, turns, moved
        self.shift, self.scale = np.zeros(3), 1.0

    def stand(self, points, weights, scale):
        """Puts the lowest of these points on the ground."""
        lowest = self.move(points, weights)[:, 1].min()
        self.shift = -np.array([0, lowest, self.moved["hips"][2]])
        self.scale = scale

    def move(self, points, weights):
        result = np.zeros_like(points)
        for column, name in enumerate(self.names):
            used = weights[:, column] > 0
            shifted = (points[used] - self.joints[name]) @ self.turns[name].T + self.moved[name]
            result[used] += weights[used, column, None] * shifted
        return (result + self.shift) * self.scale

    def bones(self):
        return {name: (self.moved[name] + self.shift) * self.scale for name in self.names}


def halfway(first, second):
    """The turn in the middle of two."""
    left, _, right = np.linalg.svd(first + second)
    return left @ right
