"""Draws seams, stitches, folds and pockets on cloth that lies flat. Everything is in
metres: heights as well, from which the slopes of the picture come."""
import numpy as np


STEP = 0.02  # So far from its edge the upper cloth lies on the table again.


def soft(value):
    value = np.clip(value, 0, 1)
    return value * value * (3 - 2 * value)


class Line:
    """Distances of all places on the cloth from a line, and how far along it they are."""

    def __init__(self, places, corners, reach):
        corners = np.asarray(corners, float)
        self.away = np.full(len(places), np.inf)
        self.along = np.zeros(len(places))
        self.side = np.zeros(len(places))  # Positive on the left of the line.
        begin = 0.0
        low, top = corners.min(axis=0) - reach, corners.max(axis=0) + reach
        near = np.nonzero(((places > low) & (places < top)).all(axis=1))[0]
        for a, b in zip(corners, corners[1:]):
            way, size = b - a, np.linalg.norm(b - a)
            if size < 1e-9:
                continue
            way = way / size
            off = places[near] - a
            on = np.clip(off @ way, 0, size)
            rest = off - on[:, None] * way
            away = np.linalg.norm(rest, axis=1)
            better = away < self.away[near]
            mine = near[better]
            self.away[mine], self.along[mine] = away[better], begin + on[better]
            self.side[mine] = np.sign(way[0] * rest[better, 1] - way[1] * rest[better, 0])
            begin += size
        self.length = begin
        self.signed = np.where(np.isfinite(self.away), self.away, 1.0) * np.where(self.side < 0, -1, 1)


class Needle:
    """Works on the cloth of one panel. `places` are the pixels that lie on it."""

    def __init__(self, places, seed):
        self.places = places
        self.height = np.zeros(len(places))
        self.light = np.ones(len(places))  # What the color is multiplied with
        self.thread = np.zeros(len(places))  # and how much thread one sees instead.
        self.chance = np.random.default_rng(seed)

    def line(self, corners, reach=0.03):
        return Line(self.places, corners, reach)

    def groove(self, line, wide=0.0012, deep=0.0007, dark=0.28):
        dip = np.exp(-(line.away / wide) ** 2)
        self.height -= deep * dip
        self.light *= 1 - dark * dip

    def step(self, line, high=0.0007, wide=0.0012, dark=0.25):
        """Cloth lies on cloth: the left side of the line is higher."""
        self.height += high * soft(line.signed / wide + 0.5) * soft(1 - np.maximum(line.signed, 0) / STEP)
        below = (line.signed < 0) * np.exp(-(line.away / (wide * 1.2)) ** 2)
        self.light *= 1 - dark * below

    def stitches(self, line, offset=0.0, long=0.0032, share=0.72, thick=0.00045, first=0.0, last=None):
        """A row of stitches beside the line, which draw the cloth in a little."""
        away = np.abs(line.signed - offset)
        on = np.mod(line.along, long) / long
        inside = (line.along > first) & (line.along < (line.length if last is None else last))
        thread = soft(1.6 - away / thick) * soft((share / 2 - np.abs(on - 0.5)) * long / 0.0004 + 0.5) * inside
        channel = np.exp(-(away / (thick * 3.2)) ** 2) * inside
        self.height += 0.00035 * thread - 0.00035 * channel * (1 - 0.4 * thread)
        self.light *= 1 - 0.16 * channel * (1 - thread)
        self.thread = np.maximum(self.thread, thread)

    def pucker(self, line, reach=0.012, high=0.00045, wave=0.011):
        """Small waves across a seam, where the thread pulled."""
        knots = np.arange(0, line.length + 3 * wave, wave / 2)
        values = self.chance.normal(size=len(knots))
        waves = np.interp(line.along, knots, values)
        strength = np.exp(-(line.away / reach) ** 2) * high
        self.height += waves * strength
        self.light *= 1 + 0.05 * np.clip(waves, -2, 2) * np.exp(-(line.away / reach) ** 2)

    def opening(self, line, dark=0.55, wide=0.0012):
        """The mouth of a pocket: its edge stands out and casts a shadow below."""
        self.step(line, high=0.0014, wide=0.001, dark=0)
        inside = (line.signed < 0.0002) * np.exp(-(line.away / (wide * 1.5)) ** 2)
        self.light *= 1 - dark * inside
        self.height -= 0.0009 * inside

    def shadow(self, place, radius, dark=0.45):
        """Below a button."""
        away = np.linalg.norm(self.places - place, axis=1)
        self.light *= 1 - dark * soft((radius * 1.35 - away) / (radius * 0.5))

    def buttonhole(self, start, end):
        """Dense stitches around a slit."""
        slit = self.line([start, end], 0.01)
        self.light *= 1 - 0.75 * np.exp(-(slit.away / 0.0005) ** 2)
        rim = soft((0.0021 - slit.away) / 0.0006) * (slit.away > 0.0005)
        self.thread = np.maximum(self.thread, rim * (0.75 + 0.25 * np.sin(slit.along * 2 * np.pi / 0.0011)))
        self.height += 0.0004 * rim
