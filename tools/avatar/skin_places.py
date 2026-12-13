"""For each point of the template for painted skins: which place of the body it shows."""
from pathlib import Path

import numpy as np

from glb import Glb
from skin_template import patches

TEMPLATE = Path(__file__).parent / "template/template.glb"
SKIN = ("Body", "Head", "Undersuit")


def skin_triangles():
    """The skin of template.glb: places in the MakeHuman skin, and places and directions in metres."""
    glb = Glb(TEMPLATE.read_bytes())
    for mesh in glb.list("meshes"):
        for part in mesh["primitives"]:
            if glb.list("materials")[part["material"]]["name"] not in SKIN:
                continue
            uv, at, up = (np.array(glb.rows(part["attributes"][name]), np.float64)
                          for name in ("TEXCOORD_0", "POSITION", "NORMAL"))
            corners = np.array(glb.values(part["indices"])[0]).reshape(-1, 3)
            yield from zip(uv[corners], at[corners], up[corners])


def patches_of(corners, every):
    """Those that hold all of a triangle, with the parts that it is in."""
    low, high = corners.min(0), corners.max(0)
    return [patch for patch in every if patch.cut[0] <= high[0] and patch.cut[2] >= low[0]
            and patch.cut[1] <= high[1] and patch.cut[3] >= low[1]]


class Places:
    def __init__(self, side):
        self.side = side
        self.at = np.full((side, side, 3), np.nan, np.float32)
        self.up = np.zeros((side, side, 3), np.float32)
        every = list(patches())
        # The face lies on top of all others, so it is drawn last.
        for is_face in (False, True):
            chosen = [patch for patch in every if (patch.part == "face") == is_face]
            for uv, at, up in skin_triangles():
                for patch in patches_of(uv, chosen):
                    self._draw(patch, uv, at, up)

    def _draw(self, patch, uv, at, up):
        (x0, x1), (y0, y1) = (sorted((patch.start[axis], patch.end[axis])) for axis in (0, 1))
        corners = np.array([patch.place(*corner) for corner in uv])
        low = np.maximum(corners.min(0), (x0, y0)) * self.side - 0.5
        high = np.minimum(corners.max(0), (x1, y1)) * self.side - 0.5
        columns, rows = (np.arange(np.ceil(low[axis]), np.floor(high[axis]) + 1).astype(int) for axis in (0, 1))
        if not len(columns) or not len(rows):
            return
        x, y = np.meshgrid((columns + 0.5) / self.side, (rows + 0.5) / self.side)
        (ax, ay), (bx, by), (cx, cy) = corners
        whole = (bx - ax) * (cy - ay) - (by - ay) * (cx - ax)
        if whole == 0:
            return
        b = ((x - ax) * (cy - ay) - (y - ay) * (cx - ax)) / whole
        c = ((bx - ax) * (y - ay) - (by - ay) * (x - ax)) / whole
        shares = np.stack((1 - b - c, b, c), -1)
        inside = (shares >= -1e-6).all(-1)
        window = np.ix_(rows, columns)
        for picture, values in ((self.at, at), (self.up, up)):
            picture[window] = np.where(inside[..., None], shares @ values, picture[window])

    @property
    def is_skin(self):
        return ~np.isnan(self.at[..., 0])

    def nearest(self, place, up=None, top=0.0, bottom=1.0):
        """Where somebody finds this place of the body, among the rows from `top` to `bottom`."""
        rows = slice(int(top * self.side), int(bottom * self.side))
        away = ((self.at[rows] - place) ** 2).sum(-1)
        if up is not None:
            away = np.where(self.up[rows] @ np.array(up) > 0.3, away, np.nan)
        row, column = np.unravel_index(np.nanargmin(away), away.shape)
        return int(column), int(row) + rows.start
