"""The meshes that a person is made of, in the rest pose and in metres."""
from dataclasses import dataclass, field

import numpy as np

from .assets import Material


@dataclass
class Part:
    name: str
    points: np.ndarray
    normals: np.ndarray
    faces: list  # [(point, uv), ...] for each face
    uvs: np.ndarray
    weights: np.ndarray  # one column for each bone of the skeleton
    material: Material
    shapes: dict = field(default_factory=dict)  # face shape -> offsets of all points
    slides: dict = field(default_factory=dict)  # end of a slider -> offsets of all points
    numbers: np.ndarray = None  # the number of each point in the standard mesh
    colors: np.ndarray = None  # for parts without a picture
    pieces: np.ndarray = None  # the part that each point came from, counted from 1

    def without_unused(self):
        used = np.unique([corner[0] for face in self.faces for corner in face])
        new = np.full(len(self.points), -1)
        new[used] = np.arange(len(used))
        return Part(self.name, self.points[used], self.normals[used],
                    [[(int(new[point]), uv) for point, uv in face] for face in self.faces], self.uvs,
                    self.weights[used], self.material,
                    *({name: offsets[used] for name, offsets in moves.items()} for moves in (self.shapes, self.slides)),
                    None if self.numbers is None else self.numbers[used])


def stiff(weights, faces):
    """Gives each piece that hangs together to the one bone that holds most of it, so that
    a tooth never stretches."""
    group = list(range(len(weights)))

    def top(point):
        while group[point] != point:
            group[point] = group[group[point]]
            point = group[point]
        return point

    for face in faces:
        for point, _ in face[1:]:
            group[top(point)] = top(face[0][0])
    owners = np.array([top(point) for point in range(len(weights))])
    result = np.zeros_like(weights)
    for owner in np.unique(owners):
        mine = owners == owner
        result[mine, weights[mine].sum(axis=0).argmax()] = 1.0
    return result


def normals_of(points, faces):
    """Smooth normals, for faces given as lists of corners."""
    normals = np.zeros_like(points)
    for size in {len(face) for face in faces}:
        corners = np.array([[point for point, _ in face] for face in faces if len(face) == size])
        a, b = points[corners[:, 2 % size]] - points[corners[:, 0]], points[corners[:, -1]] - points[corners[:, 1]]
        if size == 3:
            a, b = points[corners[:, 1]] - points[corners[:, 0]], points[corners[:, 2]] - points[corners[:, 0]]
        normal = np.cross(a, b)
        for corner in range(size):
            np.add.at(normals, corners[:, corner], normal)
    return normals / np.maximum(np.linalg.norm(normals, axis=1, keepdims=True), 1e-12)


def split_at(faces, ring, top):
    """Splits the faces of a closed skin at a ring of points: those that hang together
    with the point `top`, and the others."""
    ring = set(int(point) for point in ring)
    neighbours = {}
    for index, face in enumerate(faces):
        for point, _ in face:
            neighbours.setdefault(point, []).append(index)
    inside, todo = set(), [top]
    seen = {top}
    while todo:
        for index in neighbours[todo.pop()]:
            inside.add(index)
            for point, _ in faces[index]:
                if point not in seen and point not in ring:
                    seen.add(point)
                    todo.append(point)
    return ([face for index, face in enumerate(faces) if index in inside],
            [face for index, face in enumerate(faces) if index not in inside])


def barycentric(point, corners):
    """The share of each corner of a triangle in a point on it."""
    a, b = corners[1] - corners[0], corners[2] - corners[0]
    d = point - corners[0]
    aa, ab, bb, da, db = a @ a, a @ b, b @ b, d @ a, d @ b
    size = max(aa * bb - ab * ab, 1e-18)
    v, w = (bb * da - ab * db) / size, (aa * db - ab * da) / size
    return np.array([1 - v - w, v, w])
