"""Evens out the hem of a shirt. Some shirts have a loose strip there, which lies crooked
over the cloth on another figure."""
from collections import defaultdict

import numpy as np

# A hem lies this close to the lowest point and is at least this wide, in metres.
CLOSE, WIDE = 0.08, 0.2
# Half of how wide a vent may be, and how exactly its sides must be alike.
VENT, ALIKE = 0.025, 0.004


def pieces(pairs):
    """Groups of points that hang together."""
    beside = defaultdict(set)
    for a, b in pairs:
        beside[a].add(b)
        beside[b].add(a)
    groups = []
    while beside:
        group, waiting = set(), [next(iter(beside))]
        while waiting:
            point = waiting.pop()
            if point in beside:
                group.add(point)
                waiting += beside.pop(point)
        groups.append(sorted(group))
    return groups


def edges_of(face):
    return [tuple(sorted((face[i][0], face[(i + 1) % len(face)][0]))) for i in range(len(face))]


def without_strip(points, faces):
    """Leaves out a piece that is nothing but a ring around the hem."""
    lowest = points[[corner[0] for face in faces for corner in face], 1].min()
    strip = {point for piece in pieces(edge for face in faces for edge in edges_of(face))
             if points[piece, 1].max() < lowest + CLOSE and np.ptp(points[piece, 0]) > WIDE for point in piece}
    return [face for face in faces if face[0][0] not in strip]


def open_edges(faces):
    """Where cloth ends: the points of each collar, cuff, hem and vent."""
    uses = defaultdict(int)
    for face in faces:
        for edge in edges_of(face):
            uses[edge] += 1
    return pieces(edge for edge, count in uses.items() if count == 1)


def sewn(points, weights, faces):
    """Closes a vent in the middle of a skirt. Its sides part at every step, and there is no
    skin behind it. Only for clothes that are alike on the left and the right."""
    ends = [point for loop in open_edges(faces) for point in loop if abs(points[point, 0]) < VENT]
    points, weights, now = points.copy(), weights.copy(), np.arange(len(points))
    for left in (point for point in ends if points[point, 0] > 0):
        for right in (point for point in ends if points[point, 0] <= 0):
            if np.linalg.norm(points[left] * (-1, 1, 1) - points[right]) < ALIKE:
                points[right] = (points[left] + points[right]) / 2
                weights[right] = (weights[left] + weights[right]) / 2
                now[left] = right
    joined = [list({int(now[point]): (int(now[point]), uv) for point, uv in face}.values()) for face in faces]
    return points, weights, [face for face in joined if len(face) > 2]


def even_edge(points, faces):
    """Puts the lowest open edge on a soft curve."""
    loops = open_edges(faces)
    hem = min((loop for loop in loops if np.ptp(points[loop, 0]) > WIDE), key=lambda loop: points[loop, 1].mean())
    around = np.arctan2(points[hem, 0] - points[hem, 0].mean(), points[hem, 2] - points[hem, 2].mean())
    waves = np.stack([np.ones(len(hem)), np.cos(around), np.sin(around), np.cos(2 * around), np.sin(2 * around)], 1)
    points = points.copy()
    points[hem, 1] = waves @ np.linalg.lstsq(waves, points[hem, 1], rcond=None)[0]
    return points
