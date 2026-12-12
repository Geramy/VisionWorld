"""Simple pictures of a surface, that tell which triangle is seen where."""
import numpy as np

# The size of a cell, and how exactly what is nearer is told from what is further, in metres.
STEP, FINEST, FARTHEST = 0.008, 1e-5, 8.0
TRIANGLE_BITS = 20


class Samples:
    """Places spread over every triangle so densely that no cell of a picture is missed."""

    def __init__(self, surface):
        corners = surface.points[surface.triangles]
        longest = np.linalg.norm(corners - np.roll(corners, 1, axis=1), axis=2).max(axis=1)
        steps = np.ceil(longest / (STEP * 0.7)).astype(int).clip(1, 60)
        triangles, shares = [], []
        for count in np.unique(steps):
            here = np.nonzero(steps == count)[0]
            grid = np.array([(a + 1 / 3, b + 1 / 3) for a in range(count) for b in range(count - a)]) / count
            triangles.append(np.repeat(here, len(grid)))
            shares.append(np.tile(np.column_stack([grid, 1 - grid.sum(axis=1)]), (len(here), 1)))
        self.triangles, self.shares = np.concatenate(triangles), np.vstack(shares)

    def places(self, surface):
        return np.einsum("sc,sci->si", self.shares, surface.points[surface.triangles[self.triangles]])


class Look:
    """A picture from far away, with the triangle that is in front in each cell, or -1."""
    WIDE, HIGH = 240, 290

    def __init__(self, places, triangles, side, centre):
        around, up = np.radians(side)
        self.towards = np.array([np.sin(around) * np.cos(up), np.sin(up), np.cos(around) * np.cos(up)])
        self.right = np.array([np.cos(around), 0, -np.sin(around)])
        self.top, self.centre = np.cross(self.towards, self.right), centre
        away = places - centre
        columns = np.floor(away @ self.right / STEP).astype(int) + self.WIDE // 2
        rows = np.floor(away @ self.top / STEP).astype(int) + self.HIGH // 2
        inside = np.nonzero((columns >= 0) & (columns < self.WIDE) & (rows >= 0) & (rows < self.HIGH))[0]
        near = away[inside] @ self.towards
        # For each cell the largest number: how near a sample is, followed by its triangle.
        keys = np.full(self.HIGH * self.WIDE, -1)
        np.maximum.at(keys, rows[inside] * self.WIDE + columns[inside],
                      ((near + FARTHEST) / FINEST).astype(np.int64) << TRIANGLE_BITS | triangles[inside])
        keys = keys.reshape(self.HIGH, self.WIDE)
        self.found = np.where(keys < 0, -1, keys & ((1 << TRIANGLE_BITS) - 1))
        self.near = np.where(keys < 0, 0, (keys >> TRIANGLE_BITS) * FINEST - FARTHEST)

    def across(self, way):
        """As it looks from here, without how far away it is."""
        return np.array([way @ self.right, way @ self.top])

    def middle(self, patch):
        """The middle of some cells, in space."""
        row, column = np.argwhere(patch).mean(axis=0) - (self.HIGH // 2, self.WIDE // 2)
        return self.centre + self.right * column * STEP + self.top * row * STEP
