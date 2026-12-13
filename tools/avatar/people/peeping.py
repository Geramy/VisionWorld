"""Looks into the edges of clothes from near by, as somebody does who stands close. Runs
inside Blender."""
from collections import Counter

import numpy as np
from mathutils import Vector
from mathutils.bvhtree import BVHTree

# How far away the eyes are, in metres, and where: degrees around and up.
AWAY = (0.25, 0.6, 1.5)
FROM = tuple((around, up) for around in range(0, 360, 45) for up in (-35, 0, 35, 65))
# So many places at edges are looked at from each side, and this far beside them.
PLACES, BESIDE = 160, 0.02
EDGEWAYS = 0.1  # What is seen at a smaller angle than this has no clear side.
# A look that hits nothing went through a body if, so far behind the edge, there is something
# on nearly all sides of it.
BEHIND, ENCLOSED = (0.02, 0.05, 0.09), 0.9
VOID, SKIRT = -1, -2
# Cloth that lies double, as at a hem, may show its inner layer. It hides what is behind it,
# if its outer one follows so close, in metres.
DOUBLE = 0.015
FOLDED = 1.2  # Less than this for an angle of more than about 100 degrees.


def edges_in(surface, first):
    """The ends of all edges where clothes end or turn back, as at a hem. `first` is the
    number of the first kind that is cloth."""
    cloth = surface.kinds >= first
    mine, normals = surface.triangles[cloth], surface.normals()[cloth]
    _, place = np.unique(surface.points.round(5), axis=0, return_inverse=True)
    place = place.ravel()
    sides = np.vstack([mine[:, [0, 1]], mine[:, [1, 2]], mine[:, [2, 0]]])
    key = np.sort(place[sides], axis=1)
    _, index, same, times = np.unique(key, axis=0, return_index=True, return_inverse=True, return_counts=True)
    turned = np.zeros((len(index), 3))
    np.add.at(turned, same.ravel(), np.tile(normals, (3, 1)))
    # Two normals that point away from each other add up to little.
    index = index[(times == 1) | ((times == 2) & (np.linalg.norm(turned, axis=1) < FOLDED))]
    return sides[index][key[index, 0] != key[index, 1]]


def sides():
    """Evenly over the whole sphere, the six main ones first."""
    ways = [Vector((x, y, z)) for x in (-1, 0, 1) for y in (-1, 0, 1) for z in (-1, 0, 1) if x or y or z]
    return [way.normalized() for way in sorted(ways, key=lambda way: way.length)]


SIDES = sides()


def is_inside(tree, place):
    """Whether something is on nearly all sides of a place."""
    if sum(tree.ray_cast(place, way)[0] is not None for way in SIDES[:6]) < 5:
        return False
    return sum(tree.ray_cast(place, way)[0] is not None for way in SIDES) >= ENCLOSED * len(SIDES)


class Peeping:
    """Counts looks that end at the back of cloth or skin, or go through a body. A skirt hangs
    free on its own bones, the `helpers`: who looks into it from below does see its inside."""

    def __init__(self, surface, first, helpers=(), seed=1):
        hanging = surface.weights[:, list(helpers)].sum(axis=1) > 0.1
        self.kinds = np.where((surface.kinds >= first) & hanging[surface.triangles].any(axis=1), SKIRT, surface.kinds)
        self.edges, self.random = edges_in(surface, first), np.random.default_rng(seed)
        self.looks, self.doubled, self.backs, self.worst = 0, 0, Counter(), {}

    def look(self, posed, bones, when):
        if not len(self.edges):
            return
        tree = BVHTree.FromPolygons(posed.points.tolist(), posed.triangles.tolist())
        normals, names = posed.normals(), list(bones)
        spots = np.array([np.array(bones[name]) for name in names])
        middles = posed.points[self.edges].mean(axis=1)
        for around, up in FROM:
            a, e = np.radians(around), np.radians(up)
            side = np.array([np.sin(a) * np.cos(e), np.sin(e), np.cos(a) * np.cos(e)])
            for away in AWAY:
                chosen = middles[self.random.integers(len(middles), size=PLACES // len(AWAY))]
                aims = chosen + self.random.normal(scale=BESIDE, size=chosen.shape)
                for place, aim in zip(chosen, aims):
                    self._one(tree, normals, self.kinds, place + side * away, aim, names, spots, side, when)

    def _one(self, tree, normals, kinds, eye, aim, names, spots, side, when):
        # An eye inside somebody's body sees nothing that counts.
        if tree.ray_cast(Vector(eye), Vector(side))[0] is not None:
            return
        self.looks += 1
        way = (aim - eye) / np.linalg.norm(aim - eye)
        hit, _, index, _ = tree.ray_cast(Vector(eye), Vector(way))
        if hit is None:
            behind = [Vector(aim + way * far) for far in BEHIND]
            if not any(is_inside(tree, place) for place in behind):
                return
            hit, index = aim, None
        elif normals[index] @ way < EDGEWAYS:
            return
        else:
            _, _, next_one, _ = tree.ray_cast(hit + Vector(way) * 1e-5, Vector(way), DOUBLE)
            if next_one is not None and kinds[next_one] == kinds[index] and normals[next_one] @ way < 0:
                self.doubled += 1
                return
        bone = names[int(np.linalg.norm(spots - np.array(hit), axis=1).argmin())]
        key = (VOID if index is None else int(kinds[index]), bone)
        self.backs[key] += 1
        self.worst.setdefault(key, Counter())[when] += 1

    def report(self, level, name_of):
        """Prints what was seen. Returns how often it was something that should not be seen."""
        into_skirts = sum(times for (kind, _), times in self.backs.items() if kind == SKIRT)
        wrong = Counter({key: times for key, times in self.backs.items() if key[0] != SKIRT})
        total = sum(wrong.values())
        print(f"  version {level}: {total} of {self.looks} looks into edges end at a back or go through the body, "
              f"{into_skirts} see the inside of a skirt, {self.doubled} the inner layer of a hem")
        for (kind, bone), times in wrong.most_common(6):
            when, most = self.worst[kind, bone].most_common(1)[0]
            what = "through the body" if kind == VOID else f"back of {name_of(kind)}"
            print(f"    {what} at {bone}: {times} times, most in {when} ({most})")
        return total
