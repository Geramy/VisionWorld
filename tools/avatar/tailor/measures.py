"""Takes the measures that a shirt needs from a body."""
from dataclasses import dataclass

import numpy as np

from .outlines import hull

AROUND = 0.012  # Points so close to a height belong to it, in metres.


@dataclass
class Measures:
    chest: float  # around the widest place below the arms
    waist: float
    waist_height: float
    hips: float
    pit: np.ndarray  # the lowest point below the left arm,
    tip: np.ndarray  # the end of the left shoulder above it
    neck: np.ndarray  # and where the shoulder meets the neck.
    elbow: np.ndarray
    arm: float  # around the upper arm
    front: float  # How far the trunk reaches to the front and the back.
    back: float


def girth(form, height):
    """The length of a tape around the trunk."""
    near = (np.abs(form.points[:, 1] - height) < AROUND) & ~form.is_arm
    corners = hull(form.points[near][:, [0, 2]])
    return np.linalg.norm(np.roll(corners, -1, axis=0) - corners, axis=1).sum()


def measured(form, neck_width):
    points = form.points
    upper = form.share_of(lambda name: name == "leftUpperArm")
    lower = form.share_of(lambda name: name.startswith("leftLowerArm"))
    joint = points[(upper > 0.35) & (upper < 0.65) & (lower < 0.1)]
    joint = joint[np.argsort(joint[:, 1])]
    elbow = points[(upper > 0.3) & (lower > 0.3)].mean(axis=0)
    tree = form.near(points)
    # The head is wider than the neck, so look from below it.
    places = [tree.ray_cast((neck_width, joint[-1, 1] + 0.06, z), (0, -1, 0))[0] for z in np.linspace(-0.03, 0.06, 19)]
    neck = np.array(max((place for place in places if place is not None), key=lambda place: place[1]))
    heights = np.arange(joint[0, 1] - 0.14, joint[0, 1] - 0.01, 0.01)
    trunk = points[(np.abs(points[:, 1] - joint[0, 1]) < 0.12) & ~form.is_arm]
    way = elbow - joint.mean(axis=0)
    along = (points - joint.mean(axis=0)) @ way / (way @ way)
    ring = points[(np.abs(along - 0.5) < 0.1) & (upper > 0.6)]
    side = np.cross(way / np.linalg.norm(way), [0, 0, 1.0])
    corners = hull(np.stack([(ring - ring.mean(axis=0)) @ side, ring[:, 2]], axis=1))
    waist, waist_height = min((girth(form, height), height) for height in np.arange(0.12, joint[0, 1] - 0.1, 0.01))
    return Measures(max(girth(form, height) for height in heights), waist, waist_height,
                    max(girth(form, height) for height in np.arange(-0.05, 0.12, 0.01)),
                    joint[:3].mean(axis=0), joint[-3:].mean(axis=0), neck, elbow,
                    np.linalg.norm(np.roll(corners, -1, axis=0) - corners, axis=1).sum(),
                    trunk[:, 2].max(), trunk[:, 2].min())
