"""A garment after it fell: the simple mesh that people wear, and its pictures."""
import numpy as np
from mathutils.bvhtree import BVHTree

from people.parts import normals_of

from .baking import Bake, hollows
from .outlines import normals_at, unit
from .panels import packed, quads
from .tiles import painted, placed
from .trims import spot

PICTURE = 2048
TIP = 0.005  # Metres. How far a tip of the skin may look out between points.


def kept(count, every, always):
    """Numbers below `count`, about `every` apart, with all of those in `always`."""
    always, found = sorted({0, count - 1, *always}), {0}
    for a, b in zip(always, always[1:]):
        found |= set(np.rint(np.linspace(a, b, max(1, round((b - a) / every)) + 1)).astype(int).tolist())
    return np.array(sorted(found))


class Fallen:
    def __init__(self, points, panels, tiles, body, skin=None, every=(3, 3), across=2):
        """`body` is the tree of the skin below. `skin` has its points, for cloth that lies on it."""
        self.points, self.panels, self.tiles, self.trims = points, panels, tiles, []
        self.body, self.skin, self.tree = body, skin, None
        self.faces = np.vstack([np.zeros((0, 4), int), *(panel.faces() for panel in panels)])
        wide, high = packed(panels, across)
        self.metres = max(high, *placed(tiles, wide))
        self.picks = [np.ix_(kept(panel.net.shape[0], every[0], panel.rows),
                             kept(panel.net.shape[1], every[1], panel.columns)) for panel in panels]

    def panel(self, name, is_left=True):
        return next(panel for panel in self.panels if panel.name == name and panel.is_left == is_left)

    def mesh(self):
        """The simple mesh: points, faces as [(point, uv), ...], uvs, and which of the fine
        points come first in it."""
        corners, uvs = [np.zeros((0, 4, 2), int)], [np.zeros((0, 2))]
        for panel, pick in zip(self.panels, self.picks):
            net, first = panel.net[pick], sum(map(len, uvs))
            uvs.append((panel.places() / self.metres)[pick].reshape(-1, 2))
            corners.append(np.stack([quads(net), quads(first + np.arange(net.size).reshape(net.shape))], axis=-1))
        corners = np.vstack(corners)
        used, numbers = np.unique(corners[..., 0], return_inverse=True)
        corners[..., 0] = numbers.reshape(corners.shape[:2])
        faces = [tidy([tuple(corner) for corner in face]) for face in corners.tolist()]
        points = [self._clear(self.points[used], corners[..., 0])]
        for trim in self.trims:
            first, corner = sum(map(len, points)), iter(range(sum(map(len, uvs)), 10 ** 9))
            tile = self.tiles[trim.tile]
            faces += [[(first + point, next(corner)) for point in face] for face in trim.faces]
            points.append(trim.points)
            uvs.append((tile.corner + trim.uvs * [tile.wide, tile.high]) / self.metres)
        return np.vstack(points), [face for face in faces if len(face) > 2], np.vstack(uvs), used

    def _clear(self, points, faces, room=0.003):
        """Lifts the simple mesh where a flat face would cut through the round skin."""
        points = points.copy()
        for _ in range(6):
            lift, count = np.zeros(len(points)), np.zeros(len(points))
            ways = np.zeros_like(points)
            for corners in np.concatenate([faces, np.roll(faces, 1, axis=1)]):
                for middle in (points[corners].mean(axis=0), points[corners[:2]].mean(axis=0)):
                    place, out, _, _ = self.body.find_nearest(middle.tolist())
                    missing = room - float(np.dot(middle - np.array(place), np.array(out)))
                    if 0 < missing < 0.02:
                        lift[corners] = np.maximum(lift[corners], missing)
                        ways[corners] += np.array(out)
            points += unit(ways) * np.minimum(lift, 0.004)[:, None]
        return self._over_tips(points, faces)

    def _over_tips(self, points, faces, room=0.0015):
        """The skin has points between those of the simple mesh. They must not look out either."""
        if self.skin is None:
            return points
        low, top = points.min(axis=0) - room, points.max(axis=0) + room
        skin = self.skin[((self.skin > low) & (self.skin < top)).all(axis=1)]
        for _ in range(5):
            tree, lift = BVHTree.FromPolygons(points.tolist(), faces.tolist()), np.zeros_like(points)
            for place in skin:
                hit, out, number, _ = tree.find_nearest(place.tolist(), 0.015)
                if hit is None:
                    continue
                out, off = np.array(out), place - np.array(hit)
                missing = off @ out + room
                beside = np.linalg.norm(off - out * (off @ out)) > room
                if 0 < missing < TIP and not beside:  # What is further out belongs to a leg.
                    for corner in faces[number]:
                        if missing > np.linalg.norm(lift[corner]):
                            lift[corner] = out * missing
            points = points + lift
        return points

    def pins(self):
        """For each point of the simple mesh 1 where it is held to the body, and 0 where it
        hangs freely. Buttons and the like do what the cloth below them does."""
        points, _, _, used = self.mesh()
        fine = np.ones(len(self.points))
        for panel in self.panels:
            fine[panel.net] = np.minimum(fine[panel.net], panel.pins)
        found = np.ones(len(points))
        found[:len(used)] = fine[used]
        if len(used):
            for number in range(len(used), len(points)):
                found[number] = found[np.linalg.norm(points[:len(used)] - points[number], axis=1).argmin()]
        return found

    def baked(self, draw, fabric, dye, thread):
        """`draw` has a function for each name of a panel."""
        points, faces, _, used = self.mesh()
        bake = Bake(self.metres, PICTURE)
        painted(self.tiles, bake)
        if not self.panels:
            return bake
        low = np.zeros_like(self.points)
        low[used] = normals_of(points, faces)[:len(used)]
        fine = normals_at(self.points, self.faces)
        bake.fine = fine, hollows(self.points, self.faces, fine, 12)
        for number, (panel, pick) in enumerate(zip(self.panels, self.picks)):
            simple = np.concatenate([low[panel.net], self._along(panel)], axis=-1)
            bake.panel(panel, pick, simple, draw[panel.name], fabric, dye, thread, 10 + number)
        return bake

    def spot_on(self, panel, place, up=None):
        """The place on the fallen cloth that lies at `place` on the flat panel."""
        away = np.linalg.norm(panel.flat - place, axis=-1)
        row, column = np.unravel_index(away.argmin(), away.shape)
        row, column = np.clip(row, 1, away.shape[0] - 2), np.clip(column, 1, away.shape[1] - 2)
        net, flat = self.points[panel.net], panel.flat
        ways = np.stack([flat[row, column + 1] - flat[row, column - 1], flat[row + 1, column] - flat[row - 1, column]])
        across, down = np.linalg.solve(ways.T, place - flat[row, column])
        right, below = net[row, column + 1] - net[row, column - 1], net[row + 1, column] - net[row - 1, column]
        out = unit(np.cross(right, -below))
        place = net[row, column] + right * across + below * down
        simple = self._simple().ray_cast((place + out * 0.015).tolist(), (-out).tolist(), 0.03)[0]
        return spot(place if simple is None else np.array(simple), out, -below if up is None else up)

    def _simple(self):
        """The tree of the simple mesh without buttons, which must not stand in the air over it."""
        if self.tree is None:
            points, faces, _, _ = self.mesh()
            self.tree = BVHTree.FromPolygons(points.tolist(), [[point for point, _ in face] for face in faces])
        return self.tree

    def _along(self, panel):
        """Which way on the body it goes to the right on the picture."""
        down, across = np.gradient(self.points[panel.net], axis=(0, 1))
        flat_down, flat_across = np.gradient(panel.flat, axis=(0, 1))
        size = flat_across[..., 0] * flat_down[..., 1] - flat_across[..., 1] * flat_down[..., 0]
        return unit((across * flat_down[..., 1:] - down * flat_across[..., 1:]) * np.sign(size)[..., None])


def tidy(face):
    """Without corners that fell together, as at the crotch."""
    found = []
    for corner in face:
        if corner[0] not in [other[0] for other in found]:
            found.append(corner)
    return found
