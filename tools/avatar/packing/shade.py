"""Finds out how much of the sky each point of a person sees: less under the chin, in
folds and behind the arms."""
import numpy as np

DIRECTIONS = 96
PIXEL = 0.005
# Cloth lets so much through and throws so much back that its inside is never black.
LEAST_CLOTH = 0.3
# What is nearer than this does not count as something in the way.
TOUCHING = 0.012
STANDING = {"leftUpperArm": (2, -68), "rightUpperArm": (2, 68)}


def turn(axis, degrees):
    angle = np.radians(degrees)
    c, s = np.cos(angle), np.sin(angle)
    matrix = np.eye(3)
    a, b = [(1, 2), (2, 0), (0, 1)][axis]
    matrix[a, a], matrix[a, b], matrix[b, a], matrix[b, b] = c, -s, s, c
    return matrix


class Skin:
    """Moves the points into the pose in which people stand most of the time."""

    def __init__(self, definition, places):
        self.turns, self.moved = [], []
        numbers = {name: number for number, name in enumerate(definition.bones)}
        every = {**definition.bones, **{helper["name"]: helper for helper in definition["helpers"]}}
        for number, (name, bone) in zip(range(len(places)), every.items()):
            own = turn(*STANDING[name]) if name in STANDING else np.eye(3)
            if bone["parent"] is None:
                self.turns.append(own)
                self.moved.append(places[number])
                continue
            parent = numbers[bone["parent"]]
            self.turns.append(self.turns[parent] @ own)
            self.moved.append(self.moved[parent] + self.turns[parent] @ (places[number] - places[parent]))
        self.turns, self.moved, self.places = np.array(self.turns), np.array(self.moved), places

    def stand(self, mesh):
        points, normals = np.zeros_like(mesh.points), np.zeros_like(mesh.normals)
        for column in range(mesh.bones.shape[1]):
            bones, weights = mesh.bones[:, column], mesh.weights[:, column, None]
            turns = self.turns[bones]
            points += weights * (np.einsum("pij,pj->pi", turns, mesh.points - self.places[bones]) + self.moved[bones])
            normals += weights * np.einsum("pij,pj->pi", turns, mesh.normals)
        return points, normals / np.maximum(np.linalg.norm(normals, axis=1, keepdims=True), 1e-9)


def scattered(points, triangles):
    """So many places on the triangles that no pixel between them stays empty."""
    corners = points[triangles]
    areas = np.linalg.norm(np.cross(corners[:, 1] - corners[:, 0], corners[:, 2] - corners[:, 0]), axis=1) / 2
    counts = np.ceil(areas / (PIXEL * 0.45) ** 2).astype(int) + 3
    owner = np.repeat(np.arange(len(triangles)), counts)
    first, second = np.random.default_rng(1).random((2, len(owner)))
    over = first + second > 1
    first[over], second[over] = 1 - first[over], 1 - second[over]
    a, b, c = corners[owner].transpose(1, 0, 2)
    return a + (b - a) * first[:, None] + (c - a) * second[:, None]


def directions():
    """Evenly over the whole sphere."""
    steps = np.arange(DIRECTIONS) + 0.5
    height, angle = 1 - 2 * steps / DIRECTIONS, steps * np.pi * (1 + 5 ** 0.5)
    flat = np.sqrt(1 - height ** 2)
    return np.stack([np.cos(angle) * flat, height, np.sin(angle) * flat], axis=1)


def shade(meshes, skin, is_cloth):
    """Fills in `shade` of every mesh, from 0, nothing, to 1, the whole sky. The first
    mesh is the one that stands in the way. `is_cloth` tells it for each material."""
    points, _ = skin.stand(meshes[0])
    solid = scattered(points, np.vstack(meshes[0].triangles[:2]))
    standing = [skin.stand(mesh) for mesh in meshes]
    sums = [np.zeros(len(mesh.points)) for mesh in meshes]
    wholes = [np.zeros(len(mesh.points)) for mesh in meshes]
    for away in directions():
        across = np.cross(away, [0, 1, 0] if abs(away[1]) < 0.9 else [1, 0, 0])
        across /= np.linalg.norm(across)
        plane = np.stack([across, np.cross(away, across)])
        size = int(2.4 / PIXEL)

        def pixel(places):
            at = np.floor((places - [0, 0.9, 0]) @ plane.T / PIXEL).astype(int) + size // 2
            return at[:, 0].clip(0, size - 1) * size + at[:, 1].clip(0, size - 1)

        nearest = np.full(size * size, -np.inf)
        np.maximum.at(nearest, pixel(solid), solid @ away)
        for (places, normals), total, whole in zip(standing, sums, wholes):
            facing = (normals @ away).clip(0)
            lifted = places + normals * 0.004
            free = nearest[pixel(lifted)] < lifted @ away + TOUCHING
            total += facing * free
            whole += facing
    for mesh, total, whole in zip(meshes, sums, wholes):
        free = total / np.maximum(whole, 1e-9)
        mesh.shade = np.maximum(free, LEAST_CLOTH * is_cloth[mesh.materials])
