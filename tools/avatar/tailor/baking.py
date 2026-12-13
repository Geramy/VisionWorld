"""Makes the pictures of a garment: what is drawn on its panels, and the folds of the fine
cloth as slopes for the simple mesh that people wear."""
import numpy as np

from .outlines import unit
from .panels import quads
from .raster import drawn, triangles_of
from .sewing import Needle


def hollows(points, faces, normals, wide):
    """How deep each point lies between its neighbours, in metres: dark places of folds."""
    pairs = np.unique(np.sort(np.vstack([faces[:, [k, (k + 1) % 4]] for k in range(4)]), axis=1), axis=0)
    count = np.bincount(pairs.ravel(), minlength=len(points))[:, None]
    smooth = points
    for _ in range(wide):
        around = np.zeros_like(points)
        np.add.at(around, pairs[:, 0], smooth[pairs[:, 1]])
        np.add.at(around, pairs[:, 1], smooth[pairs[:, 0]])
        smooth = around / count
    return ((smooth - points) * normals).sum(axis=1)


class Bake:
    def __init__(self, metres, size):
        self.size, self.scale = size, size / metres
        self.fine = None  # The normals of the fine cloth and how deep each point lies.
        self.color = np.ones((size, size, 3), np.float32)
        self.slopes = np.zeros((size, size, 2), np.float32)
        self.used = np.zeros((size, size), bool)

    def panel(self, panel, pick, simple, draw, fabric, dye, thread, seed):
        """`simple` has for each point of the net the normal of the simple mesh, and the way that
        goes right on the picture. The simple mesh uses the points in `pick`."""
        net, places = panel.net, panel.places() * self.scale
        numbers = np.arange(net.size).reshape(net.shape)
        normals, deep = self.fine
        low = np.maximum(np.floor(places.reshape(-1, 2).min(axis=0)).astype(int) - 4, 0)
        top = np.minimum(np.ceil(places.reshape(-1, 2).max(axis=0)).astype(int) + 4, self.size)
        window, high_wide = (slice(low[1], top[1]), slice(low[0], top[0])), (top[1] - low[1], top[0] - low[0])
        flat = places.reshape(-1, 2) - low
        values = np.hstack([normals[net.ravel()], deep[net.ravel()][:, None]])
        faces = quads(numbers)
        fine, covered = drawn(high_wide, flat, triangles_of(faces), values, 3)
        base, _ = drawn(high_wide, flat, triangles_of(quads(numbers[pick])), simple.reshape(net.size, -1), 4)
        place = np.argwhere(covered)[:, ::-1] + 0.5
        on_cloth = (place + low) / self.scale - panel.corner
        needle = draw(Needle(on_cloth, seed), panel.lines, panel.is_left)
        light, bumps = fabric(on_cloth, needle.chance)
        light = light * needle.light * (1 - 9 * np.clip(fine[covered][:, 3], -0.004, 0.012))
        dyed = dye(on_cloth, needle.chance) if callable(dye) else np.asarray(dye)
        color = np.clip(light, 0, 1.6)[:, None] * dyed
        thread_color = np.clip(needle.light, 0.8, 1)[:, None] * np.asarray(thread)
        color = color * (1 - needle.thread[:, None]) + thread_color * needle.thread[:, None]
        heights = np.zeros(high_wide, np.float32)
        heights[covered] = needle.height + bumps
        up, right = np.gradient(heights, 1 / self.scale)
        self.slopes[window][covered] = self._turned(fine[covered][:, :3], base[covered], right[covered], up[covered])
        self.color[window][covered] = color
        self.used[window] |= covered

    def _turned(self, normals, base, right, up):
        """The normal as the simple mesh sees it: along the picture, up the picture, out."""
        out, along = unit(base[:, :3]), base[:, 3:6]
        along = unit(along - out * (along * out).sum(axis=1, keepdims=True))
        upwards = np.cross(out, along)
        normals = unit(normals)
        x, y, z = ((normals * way).sum(axis=1) for way in (along, upwards, out))
        z = np.maximum(z, 0.2)
        return np.stack([x / z - right, y / z - up], axis=1)

    def normal_picture(self):
        slopes = np.dstack([self.slopes, np.ones(self.used.shape, np.float32)])
        return unit(slopes) * 0.5 + 0.5

    def color_picture(self):
        """Between the panels the usual color, so that small copies get no bright edges."""
        color = self.color.copy()
        color[~self.used] = color[self.used].mean(axis=0)
        return color
