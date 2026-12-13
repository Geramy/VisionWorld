"""Closes clothes onto what is below them. Each edge of a piece turns in like a sewn hem,
goes on inside as a lining, and ends under the skin or the next piece, with which it moves.
So nobody can look into clothes, in no pose. Runs inside Blender."""
from collections import defaultdict
from dataclasses import replace

import numpy as np
from mathutils.bvhtree import BVHTree

from .covering import normal_of
from .following import staying_inside
from .layering import large_pieces
from .parts import barycentric
from .rims import HIDDEN, REACH, Below, edges_of, nearest_alike
from .thinning import area, triangles_of

THICK = 0.0025
# How far the lining goes in before it turns to the skin: so much times the gap between edge
# and skin, as a collar that stands off would look stuffed, but within these limits. Skirts
# take the most. There it lies so deep under its own cloth.
DEEPER, IN, WIDE_IN, DEPTH = 1.8, 0.012, 0.04, 0.004
UNDER = 0.005  # It ends so deep below the skin.
# An edge under another piece is left alone, if it is so far from the edges of that one.
DEEP = 0.035
# Where a piece lies on itself, like a collar or a strip of buttons, nothing is open.
LIES_ON = 0.025
# A collar or a pocket is sewn onto a piece that is so many times larger.
LARGER = 4
# Nobody looks into a gap this small over skin, so the lining goes straight under it. A shoe
# below trousers moves away at every step.
SKIN, CLOSE = ("Head", "Body"), 0.008
DARK = 0.62  # Of the color of the cloth, as it looks.
JUST = 0.0005  # Rays start this far from the surface that they leave.
SPOTS = (1 / 6, 1 / 2, 5 / 6)  # Where on a face of the lining to look, along both its sides.


def unit(way):
    return way / max(np.linalg.norm(way), 1e-9)


def flat_on(way, normal):
    """The direction along a surface that comes closest to `way`."""
    return unit(way - normal * (way @ normal))


class Rings:
    """New points of one piece, and what they carry."""

    def __init__(self, part):
        self.part, self.points, self.normals, self.weights = part, [], [], []
        self.moves = {"shapes": [], "slides": []}

    def add(self, point, normal, source, corners, shares):
        """Adds a point that moves like a place on `source`. Returns its number."""
        self.points.append(point)
        self.normals.append(unit(normal))
        self.weights.append(shares @ source.weights[corners])
        for kind, moves in self.moves.items():
            moves.append({name: shares @ offsets[corners] for name, offsets in getattr(source, kind).items()})
        return len(self.part.points) + len(self.points) - 1

    def keep_below(self, number, point, out):
        """Lets the sliders move a new point no further `out` than the `point` of the piece."""
        for name, offset in self.moves["slides"][number - len(self.part.points)].items():
            allowed = self.part.slides[name][point] if name in self.part.slides else 0
            offset -= out * max((offset - allowed) @ out, 0)

    def place(self, number):
        count = len(self.part.points)
        return self.part.points[number] if number < count else self.points[number - count]

    def finished(self, faces, uvs, names):
        part, count = self.part, len(self.points)
        colors = np.ones_like(part.points) if part.colors is None else part.colors
        moves = [{name: np.vstack([getattr(part, kind).get(name, np.zeros_like(part.points)),
                                   [own.get(name, np.zeros(3)) for own in self.moves[kind]]])
                  for name in names[kind]} for kind in ("shapes", "slides")]
        return replace(part, points=np.vstack([part.points, self.points]),
                       colors=np.vstack([colors, np.full((count, 3), DARK)]),
                       normals=np.vstack([part.normals, self.normals]), faces=part.faces + faces,
                       uvs=np.vstack([part.uvs, uvs]), weights=np.vstack([part.weights, self.weights]),
                       shapes=moves[0], slides=moves[1])


class Lining:
    """Makes the lining of one piece of `whole` that reaches the `others`. The pieces `over` it
    hide some of its edges, and onto those in `onto` it is sewn. `rings` is 1 far away, where an
    edge goes straight under the skin."""

    def __init__(self, part, whole, others, rings, over, onto):
        self.part, self.whole, self.others, self.rings = part, whole, others, rings
        self.onto = [tree for _, _, tree in Below(onto).surfaces]
        self.below, self.above, self.new, self.made = Below(others), Below(over), Rings(whole), {}
        self.corners = [[corner[0] for corner in face] for face in triangles_of(part.faces)]
        self.own = BVHTree.FromPolygons(part.points.tolist(), self.corners)
        self.edges, self.place = edges_of(part)
        self.outwards = {point: self._outwards(point) for edge in self.edges for point, _ in edge[:2]}
        self._leave_out_hidden(over)
        # For each place on an edge, the way into the cloth and where the cloth there looks.
        self.into, self.looks = defaultdict(lambda: np.zeros(3)), defaultdict(lambda: np.zeros(3))
        for edge in self.edges:
            self._add_directions(*edge)

    def _outwards(self, point):
        found = self.below.under(self.part.points[point], self.part.weights[point])
        return self.part.normals[point] if found is None else found[3]

    def _has_own(self, place, way, far):
        """Whether the piece itself is hit on the way."""
        return self.own.ray_cast(place + way * JUST, way, far)[0] is not None

    def _leave_out_hidden(self, over):
        points = self.part.points
        ends = np.array([piece.points[point] for piece in over for edge in edges_of(piece)[0] for point, _ in edge[:2]])

        def is_hidden(point, out):
            if self._has_own(points[point], -out, LIES_ON) or \
                    any(tree.find_nearest(points[point], LIES_ON)[0] is not None for tree in self.onto):
                return True
            return self.above.hides(points[point], out) and \
                (not len(ends) or np.linalg.norm(ends - points[point], axis=1).min() > DEEP)

        hidden = {point: is_hidden(point, out) for point, out in self.outwards.items()}
        self.edges = [edge for edge in self.edges if not all(hidden[point] for point, _ in edge[:2])]

    def _add_directions(self, a, b, face):
        corners = self.part.points[[corner[0] for corner in face]]
        start, along = self.part.points[a[0]], unit(self.part.points[b[0]] - self.part.points[a[0]])
        inner = corners.mean(axis=0) - start
        for point, _ in (a, b):
            self.into[self.place[point]] += unit(inner - along * (inner @ along))
            self.looks[self.place[point]] += normal_of(corners)

    def _is_folded(self, point, out):
        """Many clothes come with a hem: then the edge is inside already and does not look
        outwards, and its own cloth lies over it on the side away from the edge too."""
        key = self.place[point]
        way = flat_on(-self.into[key], out)
        return unit(self.looks[key]) @ out < 0.5 and \
            self._has_own(self.part.points[point] + way * IN - out * THICK, out, HIDDEN)

    def _inner(self, point, way, out, far):
        """(place, normal, corners, shares) of the lining below the cloth, `far` from its edge."""
        here = self.part.points[point]
        spot, facing, index, _ = nearest_alike(self.own, self.part, self.corners, here + way * far, REACH,
                                               self.part.weights[point])
        if spot is None:
            return None
        corners, facing = self.corners[index], np.array(facing)
        if facing @ out < 0:  # The inside of a hem. The cloth is what lies over it.
            spot, facing, index, _ = self.own.ray_cast(here + way * far + out * JUST, out, HIDDEN)
            if spot is None:
                return None
            corners, facing = self.corners[index], np.array(facing)
        shares = np.clip(barycentric(np.array(spot), self.part.points[corners]), 0, 1)
        return np.array(spot) - unit(facing) * DEPTH, facing, corners, shares / shares.sum()

    def _far(self, here, out, found):
        """How far the lining goes in. Little is seen of one that has other cloth over it, and
        a long one would come out through the bends of its own."""
        if self.above.hides(here, out):
            return IN
        return np.clip(np.linalg.norm(found[4] - here) * DEEPER, IN, WIDE_IN) if found else WIDE_IN

    def _ring_points(self, point):
        """The numbers of the new points that follow `point` to the inside."""
        key = self.place[point]
        if key in self.made:
            return self.made[key]
        here, normal, numbers = self.part.points[point], self.part.normals[point], []
        found = self.below.under(here, self.part.weights[point])
        out = normal if found is None else found[3]
        folded = found is not None and self._is_folded(point, out)
        if not folded and found is not None and normal @ out > 0:
            out = normal
        way = flat_on(self.into[key] * (-1 if folded else 1), out)
        if self.rings > 1:
            numbers.append(point if folded else self.new.add(here - out * THICK, -way, self.part, [point], np.ones(1)))
        is_close = found is not None and found[0].name in SKIN and np.linalg.norm(found[4] - here) < CLOSE
        if (self.rings > 1 and not is_close) or not found:
            far = self._far(here, out, found)
            inner = self._inner(point, way, out, far)
            if inner is not None:
                spot, facing, corners, shares = inner
                numbers.append(self.new.add(spot, -facing, self.part, corners, shares))
                found = found and (self.below.under(spot, self.part.weights[point]) or found)
        if found:
            source, corners, shares, over, hit = found
            numbers.append(self.new.add(hit - over * UNDER, -way, source, corners, shares))
            self.new.keep_below(numbers[-1], point, over)
        numbers += (numbers[-1:] or [point]) * (self.rings - len(numbers))
        self.made[key] = numbers
        return numbers

    def _lies_bare(self, left, right, numbers, out):
        """Whether a new face without cloth over it would lie on the cloth itself, or show its
        back. `left` and `right` are its sides, if it lies inside: it may come out through a
        bend of the cloth with a small part only."""
        corners = np.array([self.new.place(number) for number in numbers])
        middle, places = corners.mean(axis=0), []
        if not self._has_own(middle, out, HIDDEN) and normal_of(corners) @ out < 0:
            return True
        if len(left):
            sides = [np.array([self.new.place(number) for number in side]) for side in (left, right)]
            places = [end[1] for end in sides]
            for down in SPOTS:
                a, b = (side[0] + (side[1] - side[0]) * down for side in sides)
                places += [a + (b - a) * along for along in SPOTS]
        return any(not self._has_own(place, out, HIDDEN) and self._has_own(place + out * 2 * JUST, -out, LIES_ON)
                   for place in (middle, *places))

    def sewn(self):
        """The whole with the lining of this piece."""
        faces, uvs, part = [], [], self.whole
        for a, b, face in self.edges:
            out = unit(self.outwards[a[0]] + self.outwards[b[0]])
            middle = part.uvs[[uv for _, uv in face]].mean(axis=0)
            left, right = [a[0], *self._ring_points(a[0])], [b[0], *self._ring_points(b[0])]
            for step in range(self.rings):
                corners = {right[step]: (b, step), left[step]: (a, step)}
                for number, corner in ((left[step + 1], (a, step + 1)), (right[step + 1], (b, step + 1))):
                    corners.setdefault(number, corner)
                if len(corners) < 3:
                    continue
                sides = (left[step:step + 2], right[step:step + 2]) if step else ((), ())
                if self._lies_bare(*sides, list(corners), out):
                    break
                first = len(part.uvs) + len(uvs)
                uvs += [part.uvs[end[1]] + (middle - part.uvs[end[1]]) * 0.3 * depth
                        for end, depth in corners.values()]
                faces.append([(number, first + i) for i, number in enumerate(corners)])
        names = {kind: sorted(set(getattr(part, kind)).union(*(getattr(other, kind) for other in self.others)))
                 for kind in ("shapes", "slides")}
        return self.new.finished(faces, np.array(uvs), names) if faces else part


def lined(part, others, rings, over):
    """`part` with all its linings. Of a suit in one file, the jacket closes onto the shirt."""
    pieces, whole = large_pieces(part), part
    for number, piece in enumerate(pieces):
        rest = pieces[:number] + pieces[number + 1:]
        onto = [other for other in rest if area(other) > LARGER * area(piece)]
        whole = Lining(piece, whole, others + rest, rings, over + rest, onto).sewn()
    return staying_inside(whole, len(part.points)) if rings > 1 else whole


def with_linings(parts, rings=3):
    """Lines all clothes of a person. Like in the cast, pieces that lie over others come first."""
    skin = [part for part in parts if part.name in SKIN]
    clothes = [part for part in parts if part.name.startswith("Clothes")]
    done = {piece.name: lined(piece, skin + clothes[number + 1:], rings, clothes[:number])
            for number, piece in enumerate(clothes)}
    return [done.get(part.name, part) for part in parts]
