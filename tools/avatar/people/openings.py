"""Looks for places where a person in motion shows what clothes should hide. Runs inside
Blender."""
from dataclasses import dataclass, field, replace

import numpy as np
from mathutils import Vector
from mathutils.bvhtree import BVHTree
from mathutils.kdtree import KDTree

from checking.model import Mesh
from packing.joints import Joints, shares

from .covering import OVER, SKIRT
from .levels import TILES
from .posing import placed_bones

# Cloth slides. What lies this close to what is seen at rest may come out, in metres.
SLIDES = 0.04
# Cloth gives this many times its length, and more only over this many metres.
STRETCH, GROWN, SHORTEST = 2.5, 0.04, 0.002
# Degrees around and up from where somebody looks.
SIDES = tuple((around, 5) for around in range(0, 360, 45)) + ((0, 45), (180, 45), (0, -15), (180, -15))
NOTHING, OTHER, SKIN, CLOTH = range(4)  # Clothes0 is CLOTH, Clothes1 is CLOTH + 1 and so on.
SEEN_THROUGH = ("Hair", "Hat", "Glasses", "Sandals", "Beard", "Brows", "Lashes")
# So much of what is around a patch must be cloth, for the patch to come through and not out.
AROUND = 0.85


@dataclass
class Surface:
    """All that is drawn at one distance."""
    points: np.ndarray
    weights: np.ndarray
    triangles: np.ndarray
    kinds: np.ndarray  # Of each triangle.
    shapes: dict = field(default_factory=dict)  # What keeps joints from shrinking.
    slid: np.ndarray = None  # How far the sliders move the points.

    def middles(self):
        return self.points[self.triangles].mean(axis=1)

    def normals(self):
        a, b, c = np.moveaxis(self.points[self.triangles], 1, 0)
        normals = np.cross(b - a, c - a)
        return normals / np.maximum(np.linalg.norm(normals, axis=1, keepdims=True), 1e-12)


def kind_of(name):
    if name.startswith("Clothes"):
        return CLOTH + int(name[len("Clothes")])
    return SKIN if name.startswith("Body") else OTHER


def kinds_in_picture(middles, worn):
    """What triangles of a simple version are, from where they lie in its picture. Only parts
    that are `worn` count, as sandals and a third piece of clothes share one place there."""
    kinds = np.full(len(middles), OTHER)
    for name, (left, bottom, size) in TILES.items():
        if name not in worn:
            continue
        inside = np.all((middles * 1024 >= (left, bottom)) & (middles * 1024 < (left + size, bottom + size)), axis=1)
        kinds[inside] = -1 if name in SEEN_THROUGH else kind_of(name)
    return kinds


class Person:
    """`look` has sliders that are not at 0, and `slides` what they do, as sliding.py saves it.
    Only the form changes: the lengths of the bones stay as they are."""

    def __init__(self, glb, definition, look=None, slides=None):
        self.look, self.slides = look or {}, slides
        nodes = glb.list("nodes")
        self.names = [nodes[joint]["name"] for joint in glb.list("skins")[0]["joints"]]
        self.definition = definition
        self.bones = self._bones(glb)
        self.helpers = [self.names.index(helper["name"]) for helper in definition["helpers"]
                        if helper["name"] in self.names]
        meshes = [Mesh(glb, node) for node in nodes if "mesh" in node]
        self.worn = {mesh.name.split(".")[0] for mesh in meshes}
        # What a triangle of the plainest ones is cannot be told, as they have no picture.
        levels = [level for level in definition.levels() if level["picture"]]
        self.levels = [self._surface(glb, [mesh for mesh in meshes if mesh.level == number])
                       for number in range(len(levels))]
        self.usual = self.levels[0]
        if self.look:
            self.levels = [replace(surface, points=surface.points + surface.slid) for surface in self.levels]
        places = {name: np.array(place) for name, place, _ in self.bones}
        order = definition.drawn(places)
        joints = Joints(definition, np.array([places[name] for name in order]))
        numbers = np.array([order.index(name) for name in self.names])
        for surface in (surface for surface, level in zip(self.levels, levels) if level["shapes"]):
            most = np.argsort(-surface.weights, axis=1)[:, :4]
            surface.shapes = joints.shapes(surface.points, numbers[most], np.take_along_axis(surface.weights, most, 1))

    def _bones(self, glb):
        skin = glb.list("skins")[0]
        rests = dict(zip(self.names, np.array(glb.rows(skin["inverseBindMatrices"])).reshape(-1, 4, 4)))
        # The matrices take the body to the bone, column by column.
        places = {name: Vector(np.linalg.inv(rest.T)[:3, 3]) for name, rest in rests.items()}
        parents = {record["name"]: record["parent"] for record in self.definition["bones"] + self.definition["helpers"]}
        return [(name, places[name], parents[name]) for name in self.definition.drawn(places)]

    def _surface(self, glb, meshes):
        points, weights, triangles, kinds, slid, first = [], [], [], [], [], 0
        for mesh in meshes:
            if mesh.name.startswith(SEEN_THROUGH):
                continue
            here = np.zeros((len(mesh.points), len(self.names)))
            for row, shares in zip(here, mesh.weights):
                row[[int(joint) for joint in shares]] = list(shares.values())
            for part in mesh.parts:
                found = np.array(glb.rows(part["indices"]), int).reshape(-1, 3)
                uvs = np.array(glb.rows(part["attributes"]["TEXCOORD_0"]), float)
                kinds.append(kinds_in_picture(uvs[found].mean(axis=1) * (1, -1) + (0, 1), self.worn) if mesh.level
                             else np.full(len(found), kind_of(mesh.name)))
                triangles.append(found + first)
                first += len(uvs)
            points.append(np.array(mesh.points, float))
            slid.append(self._slid(mesh))
            weights.append(here)
        triangles, kinds = np.vstack(triangles), np.concatenate(kinds)
        return Surface(np.vstack(points), np.vstack(weights), triangles[kinds >= 0], kinds[kinds >= 0],
                       slid=np.vstack(slid))

    def _slid(self, mesh):
        points, moved = np.array(mesh.points, float), np.zeros((len(mesh.points), 3))
        if not self.look:
            return moved
        tree = KDTree(len(self.slides[f"{mesh.name}/points"]))
        for index, place in enumerate(self.slides[f"{mesh.name}/points"]):
            tree.insert(place, index)
        tree.balance()
        same = [tree.find(point)[1] for point in points]
        for slider, amount in self.look.items():
            name = f"{mesh.name}/{slider}{'+' if amount > 0 else '-'}"
            if name in self.slides:
                moved += self.slides[name][same] * abs(amount)
        return moved

    def placed(self, turns, hips):
        return {name: spot for name, (spot, _) in placed_bones(self.bones, turns, hips).items()}

    def posed(self, level, turns, hips):
        surface, rests = self.levels[level], {name: np.array(rest) for name, rest, _ in self.bones}
        placed = placed_bones(self.bones, turns, hips)
        whole = np.array([np.array(placed[name][1]) for name in self.names])
        shift = np.array([np.array(placed[name][0]) - np.array(placed[name][1]) @ rests[name] for name in self.names])
        amounts = shares(turns) if surface.shapes else {}
        rest = surface.points + sum(amounts[name] * offsets for name, offsets in surface.shapes.items())
        points = np.einsum("pb,bij,pj->pi", surface.weights, whole, rest) + surface.weights @ shift
        return Surface(points, surface.weights, surface.triangles, surface.kinds)


def stretch(surface, posed):
    """How many times longer an edge of each triangle of cloth is in a pose, or 0 where that
    is no more than cloth gives."""
    def edges(points):
        corners = points[surface.triangles]
        return np.linalg.norm(corners - np.roll(corners, 1, axis=1), axis=2)

    before, after = edges(surface.points), edges(posed.points)
    wrong = (after > before * STRETCH) & (after > before + GROWN)
    return (after / np.maximum(before, SHORTEST) * wrong).max(axis=1) * (surface.kinds >= CLOTH)


def hidden(surface, helpers=()):
    """The triangles that clothes cover at rest, and those of them that lie close under the
    cloth and well away from every edge. Skirts lift, so nothing is close under them. `helpers`
    are the bones that only skirts hang on."""
    hanging = surface.weights[:, helpers].sum(axis=1) > 0.1 if len(helpers) else np.zeros(len(surface.points), bool)
    middles, normals, away = surface.middles(), surface.normals(), np.full(len(surface.kinds), np.inf)
    loose = np.zeros(len(surface.kinds), bool)
    for kind in np.unique(surface.kinds[surface.kinds >= SKIN]):
        others = surface.triangles[(surface.kinds >= CLOTH) & (surface.kinds != kind)]
        tree = BVHTree.FromPolygons(surface.points.tolist(), others.tolist()) if len(others) else None
        for index in np.nonzero(surface.kinds == kind)[0] if tree else ():
            hit = tree.ray_cast(middles[index] + normals[index] * 1e-4, normals[index], SKIRT)
            if hit[0] is not None:
                away[index], loose[index] = hit[3], hanging[others[hit[2]]].any()
    covered, deep = away <= SKIRT, (away <= OVER) & ~loose
    open_ones = middles[~covered]
    for index in np.nonzero(deep)[0]:
        deep[index] = np.linalg.norm(open_ones - middles[index], axis=1).min() > SLIDES
    return covered, deep


def patches(wrong, width):
    """Pictures of each group of wrong cells, where at least width x width lie together."""
    solid = np.ones(np.array(wrong.shape) - width + 1, bool)
    for i in range(width):
        for j in range(width):
            solid &= wrong[i:i + solid.shape[0], j:j + solid.shape[1]]
    left, groups = {tuple(at) for at in np.argwhere(solid)}, []
    while left:
        group, todo = [], [left.pop()]
        while todo:
            i, j = todo.pop()
            group.append((i, j))
            near = {(i + a, j + b) for a in (-1, 0, 1) for b in (-1, 0, 1)} & left
            left -= near
            todo += near
        at, picture = np.array(group), np.zeros(wrong.shape, bool)
        for i in range(width):
            for j in range(width):
                picture[at[:, 0] + i, at[:, 1] + j] = True
        groups.append(picture)
    return groups


def comes_through(patch, kinds):
    """Whether one other piece is all around it. A leg that comes out below a skirt is no fault."""
    grown = patch.copy()
    for _ in range(2):
        grown[1:] |= grown[:-1]
        grown[:-1] |= grown[1:]
        grown[:, 1:] |= grown[:, :-1]
        grown[:, :-1] |= grown[:, 1:]
    own, around = np.bincount(kinds[patch]).argmax(), np.bincount(kinds[grown & ~patch], minlength=CLOTH + 1)
    cloth = around[CLOTH:].argmax() + CLOTH
    return cloth != own and around[cloth] > AROUND * around.sum()
