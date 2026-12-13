"""What a tailor draws on the panels of chino shorts."""
import numpy as np

from .outlines import evenly
from .trims import button, strip

EDGE = 0.0018  # Of stitches from the edge of the cloth.
LOOP = 0.0095  # Width of a belt loop.
BUTTON = 0.0085  # Radius of the button at the waist.
HEM = 0.026


def drawn_front(needle, lines, is_left):
    """`lines` are those of the panel by name, for a panel that lies
    as it is seen from outside."""
    common(needle, lines)
    side, band, middle = lines["side"], lines["band"], lines["middle"]
    mouth = needle.line(pocket_mouth(side, band, inwards(side, middle)))
    needle.opening(mouth if is_left else flipped(mouth))
    sign = 1 if is_left else -1
    for offset in (EDGE, 0.0075):
        needle.stitches(mouth, sign * offset)
    needle.pucker(mouth, 0.008, 0.0003)
    seam = needle.line(middle)
    if is_left:
        fly(needle, middle, band, inwards(side, middle))
        inward = inwards(side, middle)
        centre = button_place(lines)
        needle.buttonhole(centre + [inward * 0.004, 0], centre - [inward * 0.017, 0])
        needle.shadow(centre, BUTTON)
    else:
        needle.groove(seam)
    return needle


def common(needle, lines):
    for name in ("side", "leg", "middle"):
        seam = needle.line(lines[name])
        needle.groove(seam)
        needle.pucker(seam)
    band = needle.line(level(lines["band"]))
    needle.step(band)
    needle.stitches(band, EDGE)
    needle.pucker(band, 0.01, 0.0004, 0.009)
    needle.stitches(needle.line(level(lines["top"])), -0.002)
    hem = needle.line(lines["hem"], HEM + 0.03)
    turned = np.abs(hem.away - HEM)
    needle.height += 0.0005 * np.clip((HEM - hem.away) / 0.0012 + 0.5, 0, 1)
    needle.light *= 1 - 0.13 * np.exp(-((hem.away - HEM - 0.0008) / 0.001) ** 2)
    beside = hem
    beside.signed = turned
    needle.stitches(beside, 0.0022)
    needle.pucker(hem, HEM, 0.0004, 0.014)


def level(line):
    """The same line from the left to the right, so that its left side is above it."""
    return line if line[-1, 0] > line[0, 0] else line[::-1]


def inwards(side, middle):
    """1 if the middle of the body lies to the right of the side seam, as drawn."""
    return np.sign(np.mean(middle[:, 0]) - np.mean(side[:, 0]))


def button_place(lines):
    """In the middle of the waistband, a little beside its end."""
    top, below = lines["top"], lines["band"]
    centre = (top[0] + below[0]) / 2
    return centre + (top[1] - top[0]) / np.linalg.norm(top[1] - top[0]) * 0.013


def flipped(line):
    line.signed = -line.signed
    return line


def pocket_mouth(side, band, inward):
    """From the waistband, slanting down to the side."""
    start = band[np.abs(band[:, 0] - side[0, 0]).argmin()] + [inward * 0.038, 0]
    start[1] = np.interp(start[0] * inward, *sorted_by(band, inward))
    end = side[np.abs(side[:, 1] - (start[1] - 0.15)).argmin()]
    bend = (start + end) / 2 + [inward * 0.006, 0.004]
    share = np.linspace(0, 1, 24)[:, None]
    return (1 - share) ** 2 * start + 2 * share * (1 - share) * bend + share ** 2 * end


def sorted_by(line, inward):
    order = np.argsort(line[:, 0] * inward)
    return line[order, 0] * inward, line[order, 1]


def fly(needle, middle, band, inward):
    """The seam that closes over the zip, and the curved stitches beside it."""
    edge = needle.line(middle)
    needle.step(edge, high=0.0011, dark=0.3)
    low = middle[:, 1].min()
    down = middle[(middle[:, 1] < band[:, 1].max()) & (middle[:, 1] > band[:, 1].max() - 0.125)]
    down = down[np.argsort(-down[:, 1])]
    if len(down) < 4 or down[-1, 1] < low:
        return
    beside = evenly(down, 40)
    share = np.linspace(0, 1, 40)
    wide = 0.034 * np.sqrt(np.clip(1 - np.clip((share - 0.62) / 0.38, 0, 1) ** 2, 0, 1))
    beside = beside - np.stack([inward * wide, 0 * wide], axis=1)
    for offset in (0.0, 0.005):
        needle.stitches(needle.line(beside), offset)
    needle.pucker(needle.line(beside), 0.008, 0.0003)


def drawn_back(needle, lines, is_left):
    common(needle, lines)
    side, band, middle = lines["side"], lines["band"], lines["middle"]
    inward = inwards(side, middle)
    waist = band[np.argsort(band[:, 0] * inward)]
    centre = evenly(waist, 101)[52]
    dart = needle.line(np.array([centre, centre - [0, 0.062]]))
    needle.groove(dart, 0.001, 0.0006, 0.22)
    needle.pucker(dart, 0.01, 0.0003)
    top = centre - [0, 0.065]
    slope = (waist[-1, 1] - waist[0, 1]) / (waist[-1, 0] - waist[0, 0])
    across, high = np.array([1.0, slope]) / np.hypot(1, slope) * 0.063, np.array([0, 0.0105])
    box = np.array([top - across, top + across, top + across - high, top - across - high, top - across])
    welt = needle.line(np.array([top - across - high / 2, top + across - high / 2]))
    needle.opening(welt, 0.5, 0.0009)
    edge = needle.line(box)
    needle.groove(edge, 0.0008, 0.0005, 0.22)
    needle.stitches(edge, 0.0016 * np.sign(1))
    needle.stitches(edge, -0.0016)
    needle.pucker(edge, 0.008, 0.0003)
    return needle


def trims(shorts, form, cut):
    """The button over the fly, and five belt loops."""
    front = shorts.panel("front")
    found = [button(shorts.spot_on(front, button_place(front.lines)), BUTTON)]
    for panel, share in [(shorts.panel(name, is_left), share) for name in ("front", "back") for is_left in (True, False)
                         for share in ((0.42,) if name == "front" else (0.62,))] + [(shorts.panel("back"), 0.0)]:
        upper, lower = (evenly(panel.lines[name], 101)[int(share * 100)] for name in ("top", "band"))
        spots = [shorts.spot_on(panel, upper + (lower - upper) * down) for down in np.linspace(0.01, 1.14, 6)]
        lift = np.array([0.0005, 0.0032, 0.0042, 0.0042, 0.0032, 0.0005])
        found.append(strip(*(np.array([getattr(one, way) for one in spots]) for way in ("place", "out", "right")),
                           LOOP, lift))
    return found


DRAWN = {"front": drawn_front, "back": drawn_back}
