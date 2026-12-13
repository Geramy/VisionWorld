"""What a tailor draws on swimwear: elastic edges with two rows of stitches, and seams."""
import numpy as np

from .sewing import soft

BAND = 0.007


def elastic(needle, line):
    """An edge that is folded over a rubber band and draws the cloth in a little."""
    line.signed = line.away
    needle.height += 0.0006 * soft((BAND - line.away) / 0.0015 + 0.5)
    needle.light *= 1 - 0.16 * np.exp(-((line.away - BAND) / 0.0009) ** 2)
    needle.stitches(line, BAND - 0.002, long=0.0026)


def drawn_body(needle, lines, is_left):
    for name in ("side_a", "side_b"):
        if len(lines[name]) > 1:
            needle.groove(needle.line(lines[name]), 0.001, 0.0005, 0.2)
    for name in ("top", "leg_a", "leg_b"):
        if len(lines[name]) > 1:
            elastic(needle, needle.line(lines[name]))
    if len(lines["leg_a"]) < 2:  # The top of a bikini ends below the chest.
        elastic(needle, needle.line(lines["low"]))
    return needle


def drawn_strap(needle, lines, is_left):
    for name in ("edge_a", "edge_b"):
        edge = needle.line(lines[name])
        edge.signed = edge.away
        needle.stitches(edge, 0.002, long=0.0026)
    return needle


def trims(piece, form, cut):
    return []


DRAWN = {"front": drawn_body, "back": drawn_body, "strap": drawn_strap}
