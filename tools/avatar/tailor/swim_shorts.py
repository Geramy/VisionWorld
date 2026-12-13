"""What a tailor draws on swim shorts: thin cloth, an elastic waist and a cord."""
import numpy as np

from . import chinos
from .nets import curve
from .trims import cord

CORD = 0.0024
EYE = 0.019  # The cord comes out so far on either side of the middle.


def drawn_front(needle, lines, is_left):
    common(needle, lines)
    inward = chinos.inwards(lines["side"], lines["middle"])
    mouth = needle.line(chinos.pocket_mouth(lines["side"], lines["band"], inward))
    needle.opening(mouth if is_left else chinos.flipped(mouth), 0.4)
    needle.stitches(mouth, 0.002 if is_left else -0.002)
    eye = eyelet(lines)
    away = np.linalg.norm(needle.places - eye, axis=1)
    needle.light *= 1 - 0.8 * np.exp(-(away / 0.0022) ** 4)
    needle.thread = np.maximum(needle.thread, np.exp(-((away - 0.0038) / 0.0011) ** 4))
    needle.height += 0.0006 * np.exp(-((away - 0.0038) / 0.0012) ** 2)
    return needle


def drawn_back(needle, lines, is_left):
    common(needle, lines)
    return needle


def common(needle, lines):
    for name in ("side", "leg", "middle"):
        seam = needle.line(lines[name])
        needle.groove(seam, dark=0.2)
        needle.pucker(seam, 0.014, 0.0004)
    band, top = (needle.line(chinos.level(lines[name]), 0.05) for name in ("band", "top"))
    gathers(needle, band, top)
    needle.groove(band, dark=0.2)
    for line, offset in ((band, 0.002), (band, 0.014), (top, -0.003)):
        needle.stitches(line, offset)
    hem = needle.line(lines["hem"], 0.05)
    needle.light *= 1 - 0.1 * np.exp(-((hem.away - 0.021) / 0.001) ** 2)
    hem.signed = np.abs(hem.away - 0.02)
    needle.stitches(hem, 0.0015)
    needle.pucker(hem, 0.02, 0.0004, 0.016)


def gathers(needle, band, top):
    """The elastic draws the cloth into small upright folds, which run out below it."""
    knots = needle.chance.normal(size=int(band.length / 0.0045) + 4)
    waves = np.interp(band.along / 0.0045, np.arange(len(knots)), knots)
    inside = (band.signed >= 0) | (top.away < 0.04)
    strength = np.where(inside, 1.0, np.exp(-(band.away / 0.018) ** 2))
    needle.height += 0.0005 * waves * strength
    needle.light *= 1 + 0.05 * np.clip(waves, -1.6, 1.6) * strength


def eyelet(lines):
    top, below = lines["top"], lines["band"]
    along = top[1] - top[0]
    return (top[0] + below[0]) / 2 + along / np.linalg.norm(along) * EYE


def cord_ways(knot, side, down):
    """How one half of the bow goes: to the right, up and out, in metres from its eyelet. The
    `knot` is so far to the right, and the end hangs `down` a share of its full length."""
    return {
        "string": [(0, 0, -0.002), (knot * 0.3, 0.001, 0.004), (knot * 0.8, -0.002, 0.006), (knot, -0.003, 0.0075)],
        "loop": [(knot, -0.003, 0.0075), (knot + side * 0.016, 0.006, 0.0095),
                 (knot + side * 0.034, -0.001, 0.0085), (knot + side * 0.031, -0.014, 0.007),
                 (knot + side * 0.014, -0.010, 0.007), (knot, -0.004, 0.008)],
        "end": [(knot, -0.004, 0.008), (knot + side * 0.006, -0.02, 0.0085),
                (knot + side * 0.013, -0.05 * down, 0.0075), (knot + side * 0.014, -0.085 * down, 0.0065),
                (knot + side * 0.017, -0.115 * down, 0.006)]}


def trims(shorts, form, cut):
    """Two ends of a cord that are tied in a bow."""
    found = []
    for panel in (panel for panel in shorts.panels if panel.name == "front"):
        where = shorts.spot_on(panel, eyelet(panel.lines))
        side = 1.0 if panel.is_left else -1.0  # Towards the side of the body.
        ways = cord_ways(-side * EYE, side, 1.0 if panel.is_left else 0.82)
        for name, way in ways.items():
            line = curve(way, {"string": 6, "loop": 14, "end": 12}[name])
            places = where.at(*line.T)
            outs = np.tile(where.out, (len(places), 1))
            found.append(cord(places, outs, CORD if name != "loop" else CORD * 0.92))
    lines = shorts.panel("front").lines
    middle = shorts.spot_on(shorts.panel("front"), (lines["top"][0] + lines["band"][0]) / 2)
    around = np.linspace(0, 2 * np.pi, 9)
    ring = middle.at(0.0035 * np.cos(around), -0.003 + 0.0045 * np.sin(around), np.full(9, 0.0085))
    found.append(cord(ring, np.tile(middle.out, (9, 1)), CORD * 1.1))
    return found


DRAWN = {"front": drawn_front, "back": drawn_back}
