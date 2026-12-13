"""Keeps folds of cloth from being lit from the wrong side."""
from dataclasses import replace

import numpy as np

# One normal for both sides of a sharp fold may point away from one of them, which is black
# then. Below this cosine to its face a corner gets a normal of its own, from the faces
# around it that look the same way, to within about 60 degrees.
TURNED, ALIKE = 0.3, 0.5


def unit(ways):
    return ways / np.maximum(np.linalg.norm(ways, axis=-1, keepdims=True), 1e-12)


def facing(points, face):
    """The normal of a face, as long as the face is large."""
    corners = points[[corner for corner, _ in face]]
    return np.cross(corners[1:-1] - corners[0], corners[2:] - corners[0]).sum(axis=0)


def creased(part):
    """`part` with a second point at each fold where one normal does not do."""
    _, place = np.unique(part.points.round(5), axis=0, return_inverse=True)
    place = place.ravel()
    ways = np.array([facing(part.points, face) for face in part.faces])
    looks, around = unit(ways), [[] for _ in range(place.max() + 1)]
    for number, face in enumerate(part.faces):
        for corner, _ in face:
            around[place[corner]].append(number)
    faces, sources, normals, made = [], [], [], {}
    for number, face in enumerate(part.faces):
        corners = []
        for corner, uv in face:
            if ways[number].any() and part.normals[corner] @ looks[number] < TURNED:
                beside = [other for other in around[place[corner]] if looks[other] @ looks[number] > ALIKE]
                normal = unit(ways[beside].sum(axis=0))
                key = (corner, *normal.round(1))
                if key not in made:
                    made[key] = len(part.points) + len(sources)
                    sources.append(corner)
                    normals.append(normal)
                corner = made[key]
            corners.append((corner, uv))
        faces.append(corners)
    if not sources:
        return part
    rows = np.concatenate([np.arange(len(part.points)), sources])
    moves = [{name: offsets[rows] for name, offsets in kind.items()} for kind in (part.shapes, part.slides)]
    return replace(part, points=part.points[rows], normals=np.vstack([part.normals, normals]), faces=faces,
                   weights=part.weights[rows], shapes=moves[0], slides=moves[1],
                   numbers=None if part.numbers is None else part.numbers[rows],
                   colors=None if part.colors is None else part.colors[rows])
