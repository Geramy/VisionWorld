"""Closes clothes onto what is below them. Each edge of a piece turns in like a sewn hem,
goes on inside as a lining, and ends under the skin or the next piece, with which it moves.
So nobody can look into clothes, in no pose. Runs inside Blender."""
from collections import defaultdict
from dataclasses import replace

import numpy as np
from mathutils.bvhtree import BVHTree

from .parts import barycentric
from .thinning import triangles_of

THICK = 0.0025
# How far the lining goes in before it turns to the skin, and in wide openings, such as
# skirts, where there is none near by.
IN, WIDE_IN = 0.012, 0.04
# It looks this far for what is below, and ends so deep under it, in metres.
REACH, UNDER = 0.07, 0.005
# Loops shorter than this are button holes and the like.
SHORTEST = 0.12
# An edge with another piece this close over it is not seen, if it is so far from the edges
# of that piece.
HIDDEN, DEEP = 0.04, 0.035
SUNK = 0.02
# Where a piece lies on itself, like a collar or a strip of buttons, nothing is open.
LIES_ON = 0.012
AROUND = np.array([(1.0, 0, 0), (-1, 0, 0), (0, 0, 1), (0, 0, -1)])
DARK = 0.62  # Of the color of the cloth, as it looks.


class Below:
    """The surfaces of the other parts, with all that their points carry."""

    def __init__(self, parts):
        self.surfaces = []
        for part in parts:
            faces = [[corner[0] for corner in face] for face in triangles_of(part.faces)]
            self.surfaces.append((part, faces, BVHTree.FromPolygons(part.points.tolist(), faces)))

    def under(self, place):
        """(part, corners, shares, normal, place) of the nearest surface that lies below a
        place. Skin may also lie a little over it: there the cloth has sunk in."""
        best, least = None, REACH
        for part, faces, tree in self.surfaces:
            hit, normal, index, away = tree.find_nearest(place, least)
            if hit is None:
                continue
            over = (place - np.array(hit)) @ np.array(normal)
            if over < (-SUNK if part.name in ("Head", "Body") else 0.0):
                continue
            best, least = (part, faces[index], np.array(normal), np.array(hit)), away
        if best is None:
            return None
        part, corners, normal, hit = best
        shares = np.clip(barycentric(hit, part.points[corners]), 0, 1)
        return part, corners, shares / shares.sum(), normal, hit

    def hides(self, place, outwards):
        """Whether one of these surfaces lies over a place, or all around it."""
        def hit(way):
            return any(tree.ray_cast(place + way * 0.001, way, HIDDEN)[0] is not None for _, _, tree in self.surfaces)

        return hit(outwards) or all(any(tree.ray_cast(place, way)[0] is not None for _, _, tree in self.surfaces)
                                    for way in AROUND)


def edges_of(part):
    """(point, uv) of both ends of each open edge as the face has them, and its face."""
    _, place = np.unique(part.points.round(5), axis=0, return_inverse=True)
    place, found = place.ravel(), defaultdict(list)
    for face in part.faces:
        for a, b in zip(face, face[1:] + face[:1]):
            if place[a[0]] != place[b[0]]:
                found[frozenset((place[a[0]], place[b[0]]))].append((a, b, face))
    open_ones = [same[0] for same in found.values() if len(same) == 1]
    beside = defaultdict(list)
    for edge in open_ones:
        for end in edge[:2]:
            beside[place[end[0]]].append(edge)
    kept, seen = [], set()
    for start in list(beside):
        loop, waiting = {}, [start]
        while waiting:
            at = waiting.pop()
            if at in seen:
                continue
            seen.add(at)
            for edge in beside[at]:
                loop[id(edge)] = edge
                waiting += [place[end[0]] for end in edge[:2]]
        if sum(np.linalg.norm(part.points[a[0]] - part.points[b[0]]) for a, b, _ in loop.values()) > SHORTEST:
            kept += loop.values()
    return kept, place


def flat_on(way, normal):
    """The direction along a surface that comes closest to `way`."""
    way = way - normal * (way @ normal)
    return way / max(np.linalg.norm(way), 1e-9)


def blended(moves, corners, shares):
    return {name: shares @ offsets[corners] for name, offsets in moves.items()}


class Rings:
    """New points of one piece, and what they carry."""

    def __init__(self, part):
        self.part, self.points, self.normals, self.weights = part, [], [], []
        self.moves = {"shapes": [], "slides": []}

    def add(self, point, normal, source, corners, shares):
        self.points.append(point)
        self.normals.append(normal / max(np.linalg.norm(normal), 1e-9))
        self.weights.append(shares @ source.weights[corners])
        for kind, moves in self.moves.items():
            moves.append(blended(getattr(source, kind), corners, shares))
        return len(self.part.points) + len(self.points) - 1

    def finished(self, faces, uvs, names):
        part, count = self.part, len(self.part.points)
        colors = np.ones((count + len(self.points), 3)) if part.colors is None else np.vstack(
            [part.colors, np.ones((len(self.points), 3))])
        colors[count:] *= DARK
        moves = [{name: np.vstack([getattr(part, kind).get(name, np.zeros_like(part.points)),
                                   [own.get(name, np.zeros(3)) for own in self.moves[kind]]])
                  for name in names[kind]} for kind in ("shapes", "slides")]
        return replace(part, points=np.vstack([part.points, self.points]), colors=colors,
                       normals=np.vstack([part.normals, self.normals]), faces=part.faces + faces,
                       uvs=np.vstack([part.uvs, uvs]), weights=np.vstack([part.weights, self.weights]),
                       shapes=moves[0], slides=moves[1])


def lined(part, others, rings=3, over=()):
    """`part` with a hem and a lining that reaches the `others`, but for edges that the pieces
    `over` it hide. `rings` is 1 far away, where the edge goes straight under the skin."""
    edges, place = edges_of(part)
    if not edges or not others:
        return part
    corners_of = [[corner[0] for corner in face] for face in triangles_of(part.faces)]
    own = BVHTree.FromPolygons(part.points.tolist(), corners_of)
    below, above, into = Below(others), Below(over), defaultdict(lambda: np.zeros(3))
    outwards = {}
    for point in {end[0] for edge in edges for end in edge[:2]}:
        found = below.under(part.points[point])
        outwards[point] = part.normals[point] if found is None else found[3]
    ends = [piece.points[end[0]] for piece in over for edge in edges_of(piece)[0] for end in edge[:2]]
    unseen = {point: above.hides(part.points[point], out) and
              (not ends or np.linalg.norm(np.array(ends) - part.points[point], axis=1).min() > DEEP)
              or own.ray_cast(part.points[point] - out * 0.0005, -out, LIES_ON)[0] is not None
              for point, out in outwards.items()}
    edges = [edge for edge in edges if not all(unseen[point] for point, _ in edge[:2])]
    for a, b, face in edges:
        along = part.points[b[0]] - part.points[a[0]]
        inner = part.points[[corner[0] for corner in face]].mean(axis=0) - part.points[a[0]]
        inner -= along * (inner @ along) / max(along @ along, 1e-12)
        for end in (a, b):
            into[place[end[0]]] += inner / max(np.linalg.norm(inner), 1e-9)
    new, made = Rings(part), {}

    def ring_points(point):
        """The numbers of the new points that follow `point` to the inside."""
        key = place[point]
        if key in made:
            return made[key]
        here, normal = part.points[point], part.normals[point]
        found, numbers, one, whole = below.under(here), [], [point], np.ones(1)
        # Many clothes come with a hem: then the edge is inside already, and its own cloth lies
        # over it on the side away from the edge too.
        out = normal if found is None else found[3]
        way = flat_on(-into[key], out)
        folded = found is not None and own.ray_cast(here + way * IN - out * THICK, out, HIDDEN)[0] is not None
        if not folded:
            out = normal if found is None or normal @ found[3] > 0 else found[3]
            way = flat_on(into[key], out)
        if rings > 1 and not folded:
            numbers.append(new.add(here - out * THICK, -way, part, one, whole))
        elif rings > 1:
            numbers.append(point)
        if rings > 1 or not found:
            inner, facing = here + way * IN, out
            if not folded:
                spot, facing, index, _ = own.find_nearest(here + way * (IN if found else WIDE_IN))
                corners, facing = corners_of[index], np.array(facing)
                shares = np.clip(barycentric(np.array(spot), part.points[corners]), 0, 1)
                inner, one, whole = np.array(spot) - facing * THICK, corners, shares / shares.sum()
            if own.ray_cast(inner + out * 0.0005, out, HIDDEN)[0] is None and numbers:
                numbers.append(numbers[-1])  # Nothing would cover it there.
            else:
                numbers.append(new.add(inner, -facing, part, one, whole))
            found = found and (below.under(inner) or found)
        if found:
            source, corners, shares, over_it, hit = found
            numbers.append(new.add(hit - over_it * UNDER, -way, source, corners, shares))
        numbers += numbers[-1:] * (rings - len(numbers))
        made[key] = numbers
        return numbers

    def lies_bare(quad, out):
        """Whether new faces would lie on the cloth itself with nothing over them."""
        count = len(part.points)
        middle = np.mean([part.points[point] if point < count else new.points[point - count] for point in quad], axis=0)
        return own.ray_cast(middle + out * 0.0005, out, HIDDEN)[0] is None and \
            own.ray_cast(middle + out * 0.0005, -out, LIES_ON)[0] is not None

    faces, uvs = [], []
    for a, b, face in edges:
        out = outwards[a[0]] + outwards[b[0]]
        out = out / max(np.linalg.norm(out), 1e-9)
        middle = part.uvs[[uv for _, uv in face]].mean(axis=0)
        left, right = [a[0], *ring_points(a[0])], [b[0], *ring_points(b[0])]
        for step in range(rings):
            quad = [(right[step], b[1], step), (left[step], a[1], step), (left[step + 1], a[1], step + 1),
                    (right[step + 1], b[1], step + 1)]
            if lies_bare([point for point, _, _ in quad], out):
                break
            corners, used = [], set()
            for point, uv, depth in quad:
                if point in used:
                    continue
                used.add(point)
                uvs.append(part.uvs[uv] + (middle - part.uvs[uv]) * min(depth * 0.3, 0.9))
                corners.append((point, len(part.uvs) + len(uvs) - 1))
            if len(corners) > 2:
                faces.append(corners)
    names = {kind: sorted(set(getattr(part, kind)).union(*(getattr(other, kind) for other in others)))
             for kind in ("shapes", "slides")}
    return new.finished(faces, np.array(uvs), names) if faces else part


def with_linings(parts, rings=3):
    """Lines all clothes of a person. Like in the cast, pieces that lie over others come first."""
    skin = [part for part in parts if part.name in ("Head", "Body")]
    clothes = [part for part in parts if part.name.startswith("Clothes")]
    done = {piece.name: lined(piece, skin + clothes[number + 1:], rings, clothes[:number])
            for number, piece in enumerate(clothes)}
    return [done.get(part.name, part) for part in parts]
