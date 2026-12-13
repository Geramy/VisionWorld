"""The body that a piece is cut for. All in metres, y up and looking along z, in the pose of
MakeHuman's base mesh. Runs inside Blender."""
from copy import copy

import numpy as np
from mathutils.bvhtree import BVHTree

from people.figure import BODY_POINTS, METRES, Figures
from people.skinning import load_weights

from .outlines import normals_at

ARMS = ("UpperArm", "LowerArm", "LowerArmTwist", "Hand", "Thumb", "Index", "Middle", "Ring", "Little")
NEAR = 0.05
BODIES = {
    "woman": {"gender": 0.0, "age": 0.5, "muscle": 0.55, "weight": 0.5, "proportions": 0.7},
    "man": {"gender": 1.0, "age": 0.5, "muscle": 0.6, "weight": 0.52, "proportions": 0.7},
}


class DressForm:
    def __init__(self, sources, definition, body):
        figures = Figures(sources)
        self.points = figures.points(BODIES[body])[:BODY_POINTS] * METRES
        self.faces = [[point for point, _ in face] for face in figures.groups["body"]]
        self.names = list(definition.bones)
        self.weights = load_weights(sources, self.names, len(figures.base))[:BODY_POINTS]
        self.is_arm = self.share_of(lambda name: any(part in name for part in ARMS)) > 0.3
        self.whole = self.tree(self.faces)

    def share_of(self, wanted):
        return self.weights[:, [wanted(name) for name in self.names]].sum(axis=1)

    def tree(self, faces):
        return BVHTree.FromPolygons(self.points.tolist(), faces)

    def left_without_arms(self):
        """The left half alone, so that looking inwards never meets the other leg."""
        return self.tree([face for face in self.faces
                          if not self.is_arm[face].any() and self.points[face, 0].mean() > -0.002])

    def rounded(self, level):
        """The same body with a softer front below `level`, the height of the arm pits. Cloth
        does not follow the chest into every point, and never goes into the skin."""
        chest = ((np.abs(self.points[:, 1] - level + 0.07) < 0.1) & (self.points[:, 2] > 0.05) & ~self.is_arm)[:, None]
        pairs = [(face[k], face[(k + 1) % 4]) for face in self.faces for k in range(4)]
        pairs = np.unique(np.sort(pairs, axis=1), axis=0)
        count = np.bincount(pairs.ravel(), minlength=len(self.points))[:, None]

        def softer(values, times):
            for _ in range(times):
                around = np.zeros_like(values)
                np.add.at(around, pairs[:, 0], values[pairs[:, 1]])
                np.add.at(around, pairs[:, 1], values[pairs[:, 0]])
                values = np.where(chest, (values + around / count) / 2, values)
            return values

        soft, out = softer(self.points, 8), normals_at(self.points, np.array(self.faces))
        missing = ((self.points - soft) * out).sum(axis=1, keepdims=True)
        other = copy(self)
        other.points = soft + out * softer(np.maximum(missing, 0), 5) * 1.25
        return other

    def near(self, points, with_arms=False):
        """The part of the body that cloth at `points` can touch."""
        low, top = points.min(axis=0) - NEAR, points.max(axis=0) + NEAR
        inside = ((self.points > low) & (self.points < top)).all(axis=1)
        if not with_arms:
            inside &= ~self.is_arm
        return self.tree([face for face in self.faces if inside[face].any()])

    def seen_from(self, tree, centre, directions, start):
        """How far from `centre` the body goes in each direction, or 0 where it is not met.
        Looks inwards from `start` metres away."""
        far = np.broadcast_to(start, len(directions))
        found = [tree.ray_cast(centre + way * away, -way, away) for way, away in zip(directions, far)]
        return np.array([0.0 if hit is None else away - gone for (hit, _, _, gone), away in zip(found, far)])
