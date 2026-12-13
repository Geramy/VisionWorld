"""Where each place of the MakeHuman skin lies on the template for painted skins.

skin_template.json holds the layout; generate_cpp.py gives it to the app. People have files that
were painted on it, so after a change those can only be chosen if the app still knows the old one.
Skins that are worn already stay as they are: they are kept in the cuts of SkinLayout. Cuts and "from" are left, top, right and bottom in the MakeHuman
skin, in steps of 1 / grid. Places on the template are points of a template of side x side.
A turned part lies a quarter to the right, as heads lie on their side in the MakeHuman skin.
"""
import json
from dataclasses import dataclass
from pathlib import Path

LAYOUT = json.loads((Path(__file__).parent / "skin_template.json").read_text(encoding="utf-8"))


@dataclass(frozen=True)
class Patch:
    """All in shares of the pictures. `start` on the template is where the left upper corner of
    `cut` lies, and `end` where the other one does."""
    part: str
    cut: tuple
    start: tuple
    end: tuple
    turned: bool

    def place(self, u, v):
        """On the template, for a place in the skin."""
        down, right = (u - self.cut[0]) / (self.cut[2] - self.cut[0]), (v - self.cut[1]) / (self.cut[3] - self.cut[1])
        if not self.turned:
            down, right = right, down
        return (self.start[0] + (self.end[0] - self.start[0]) * right,
                self.start[1] + (self.end[1] - self.start[1]) * down)

    def skin(self, x, y):
        """The opposite of place()."""
        right = (x - self.start[0]) / (self.end[0] - self.start[0])
        down = (y - self.start[1]) / (self.end[1] - self.start[1])
        if not self.turned:
            down, right = right, down
        return (self.cut[0] + (self.cut[2] - self.cut[0]) * down, self.cut[1] + (self.cut[3] - self.cut[1]) * right)


def patches():
    """Later ones cover earlier ones, so the face comes last."""
    grid, side = LAYOUT["grid"], LAYOUT["side"]
    for part in LAYOUT["parts"]:
        (x, y), scale = part["at"], part["scale"]
        for cut in part["cuts"]:
            corners = [(x - v * scale, y + u * scale) if part["turned"] else (x + u * scale, y + v * scale)
                       for u, v in (cut[:2], cut[2:])]
            yield Patch(part["name"], _shares(cut, grid), *(_shares(corner, side) for corner in corners), part["turned"])
    face = LAYOUT["face"]
    left, top, right, bottom = face["from"]
    us, vs = _steps(left, right, len(face["down"])), _steps(bottom, top, len(face["across"]))
    for row in range(len(us) - 1):
        for column in range(len(vs) - 1):
            # Across the template the skin goes backwards.
            cut = (us[row], vs[column + 1], us[row + 1], vs[column])
            start, end = (face["across"][column + 1], face["down"][row]), (face["across"][column], face["down"][row + 1])
            yield Patch("face", _shares(cut, grid), _shares(start, side), _shares(end, side), True)


def _steps(first, last, count):
    return [first + (last - first) * number / (count - 1) for number in range(count)]


def _shares(values, whole):
    return tuple(float(value) / whole for value in values)
