"""What a tailor draws on a T-shirt."""
import numpy as np

from .sewing import soft

NECKBAND = 0.019
HEM = 0.02


def drawn_body(needle, lines, is_left):
    for name in ("shoulder_a", "shoulder_b", "hole_a", "hole_b", "side_a", "side_b"):
        seam = needle.line(lines[name])
        needle.groove(seam, 0.0011, 0.0006, 0.22)
        needle.pucker(seam, 0.01, 0.0002, 0.013)
    neckband(needle, needle.line(lines["neck"], 0.05))
    hem(needle, needle.line(lines["hem"], 0.05))
    return needle


def drawn_sleeve(needle, lines, is_left):
    for name in ("cap", "under_a", "under_b"):
        seam = needle.line(lines[name])
        needle.groove(seam, 0.0011, 0.0006, 0.22)
        needle.pucker(seam, 0.01, 0.0002, 0.013)
    hem(needle, needle.line(lines["hem"], 0.05))
    return needle


def neckband(needle, neck):
    """A ribbed band, sewn on and folded."""
    inside = neck.away < NECKBAND
    ribs = np.abs(np.sin(np.pi * neck.along / 0.0028))
    needle.height += inside * (0.0003 * ribs + 0.0011 * soft((NECKBAND - neck.away) / 0.003))
    needle.light *= 1 - inside * 0.1 * (1 - ribs)
    needle.light *= 1 - 0.24 * np.exp(-((neck.away - NECKBAND - 0.0004) / 0.0011) ** 2)
    neck.signed = neck.away
    needle.stitches(neck, NECKBAND + 0.0035, long=0.0026)


def hem(needle, edge):
    """Two rows of stitches, which draw small waves into knitted cloth."""
    needle.height += 0.0004 * soft((HEM - edge.away) / 0.002 + 0.5)
    edge.signed = edge.away
    for offset in (HEM - 0.004, HEM + 0.0015):
        needle.stitches(edge, offset, long=0.0028)
    edge.away = np.abs(edge.away - HEM)
    needle.pucker(edge, 0.014, 0.0003, 0.012)


def trims(shirt, form, cut):
    return []


DRAWN = {"front": drawn_body, "back": drawn_body, "sleeve": drawn_sleeve}
