"""What a tailor draws on a tank top and on a summer dress: bands around the neck and the arm
holes, seams, and a hem."""
import numpy as np

from .sewing import soft
from .t_shirt import hem

BAND = 0.009


def drawn(needle, lines, is_left):
    for name in ("shoulder_a", "shoulder_b", "side_a", "side_b"):
        seam = needle.line(lines[name])
        needle.groove(seam, 0.0011, 0.0006, 0.22)
        needle.pucker(seam, 0.01, 0.0002, 0.013)
    for name in ("neck", "hole_a", "hole_b"):
        band(needle, needle.line(lines[name], 0.04))
    hem(needle, needle.line(lines["hem"], 0.05))
    return needle


def band(needle, edge):
    """A narrow strip, folded around the edge and sewn on."""
    needle.height += 0.0009 * soft((BAND - edge.away) / 0.0015 + 0.5)
    needle.light *= 1 - 0.22 * np.exp(-((edge.away - BAND - 0.0006) / 0.001) ** 2)
    edge.signed = edge.away
    needle.stitches(edge, BAND - 0.002, long=0.0026)
    edge.away = np.abs(edge.away - BAND)
    needle.pucker(edge, 0.008, 0.00012, 0.01)


def trims(piece, form, cut):
    return []


DRAWN = {"front": drawn, "back": drawn}
