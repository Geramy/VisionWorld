"""What a tailor draws on a shirt that opens in front, and its buttons."""
import numpy as np

from . import t_shirt
from .collar import with_collar
from .shirt import sewn_shirt
from .trims import button

BUTTON = 0.0056  # Its radius in metres.
APART = 0.088
PLACKET = 0.016  # Half as wide as the strip that carries the buttons.
POCKET = 0.052, 0.125  # Half as wide, and as high, as the pocket on the chest.
YOKE = 0.085  # So far below the neck the seam across the back lies.


def sewn(form, cut, cloth):
    points, panels = sewn_shirt(form, cut, cloth)
    return with_collar(points, panels, form.near(form.points, with_arms=True), cut.collar)


def seams(needle, lines, names):
    for name in names:
        seam = needle.line(lines[name])
        needle.groove(seam, 0.0011, 0.0006, 0.24)
        needle.pucker(seam, 0.011, 0.0004, 0.014)


def hem(needle, edge, wide):
    edge.signed = edge.away
    needle.stitches(edge, wide)
    needle.height += 0.0005 * t_shirt.soft((wide + 0.001 - edge.away) / 0.002 + 0.5)
    edge.away = np.abs(edge.away - wide)
    needle.pucker(edge, 0.013, 0.0004, 0.013)


def vents(needle, lines):
    for name in ("vent_a", "vent_b"):
        if name in lines:
            edge = needle.line(lines[name])
            edge.signed = edge.away
            needle.stitches(edge, 0.007)


def drawn_front(needle, lines, is_left):
    seams(needle, lines, ("shoulder_a", "shoulder_b", "hole_a", "hole_b", "side_a", "side_b"))
    hem(needle, needle.line(lines["hem"], 0.05), 0.018)
    vents(needle, lines)
    neck = needle.line(lines["neck"])
    neck.signed = neck.away
    needle.stitches(neck, 0.005)
    low, high = lines["hem"][:, 1].min(), lines["neck"][:, 1].min()
    edge = needle.line([[-PLACKET, high + 0.03], [-PLACKET, low]])
    needle.step(edge, high=0.0012, dark=0.34)
    needle.stitches(edge, 0.005)
    needle.pucker(edge, 0.01, 0.00035)
    other = needle.line([[PLACKET, high + 0.03], [PLACKET, low]])
    needle.stitches(other)
    needle.pucker(other, 0.01, 0.0004)
    for place in button_places(lines):
        needle.shadow(place, BUTTON)
        needle.buttonhole(place - [0, 0.0085], place + [0, 0.0085])
    pocket(needle, np.array([0.092, (lines["side_b"][0, 1] + 0.012)]))
    return needle


def pocket(needle, top):
    half, high = POCKET
    corners = top + np.array([[-half, 0], [-half, -high * 0.88], [0, -high], [half, -high * 0.88], [half, 0]])
    edge = needle.line(corners)
    needle.step(edge, high=0.0008, dark=0.24)
    needle.stitches(edge, 0.002)
    needle.pucker(edge, 0.008, 0.0003)
    mouth = needle.line([top + [half, 0], top - [half, 0]])
    needle.opening(mouth, 0.4, 0.0009)
    needle.stitches(mouth, 0.022)


def drawn_back(needle, lines, is_left):
    seams(needle, lines, ("shoulder_a", "shoulder_b", "hole_a", "hole_b", "side_a", "side_b"))
    hem(needle, needle.line(lines["hem"], 0.05), 0.018)
    vents(needle, lines)
    high = lines["neck"][:, 1].max() - YOKE
    wide = max(abs(lines["hole_a"][:, 0]).max(), abs(lines["hole_b"][:, 0]).max())
    yoke = needle.line([[wide, high], [-wide, high]])
    needle.step(yoke, high=0.0007, dark=0.24)
    needle.stitches(yoke, -0.0025)
    needle.pucker(yoke, 0.011, 0.0004)
    return needle


def drawn_sleeve(needle, lines, is_left):
    seams(needle, lines, ("cap", "under_a", "under_b"))
    hem(needle, needle.line(lines["hem"], 0.05), 0.024)
    return needle


def drawn_collar(needle, lines, is_left):
    for name in ("edge", "end_a", "end_b"):
        edge = needle.line(lines[name])
        edge.signed = edge.away
        needle.stitches(edge, 0.005, long=0.0028)
        needle.pucker(edge, 0.009, 0.00025)
    return needle


def button_places(lines):
    """From a little below the neckline down to a hand's width over the hem."""
    high, low = lines["neck"][:, 1].min() - 0.032, lines["hem"][:, 1].min() + 0.07
    return [np.array([0.0, high - APART * number]) for number in range(int((high - low) / APART) + 1)]


def trims(shirt, form, cut):
    front = shirt.panel("front")
    return [button(shirt.spot_on(front, place), BUTTON) for place in button_places(front.lines)]


DRAWN = {"front": drawn_front, "back": drawn_back, "sleeve": drawn_sleeve, "collar": drawn_collar}
