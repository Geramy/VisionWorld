"""Cuts trousers and shorts: two tubes that meet in a seam between the legs.

Each half is a net of rows, from the waist to the hem, and columns, from the front around
the side to the back. Its first and last column are the seam in the middle, and below the
crotch the one along the inside of the leg. All in metres."""
from dataclasses import dataclass

import numpy as np

from .outlines import evenly, hull_radii, length_along

SIDE_RISE = 0.012  # The row at the crotch is this much higher at the side.
SMOOTHINGS = 30


@dataclass
class Cut:
    top: float  # Height of the upper edge over the crotch.
    inseam: float  # Length of the leg on the inside.
    band: float = 0.04  # Width of the waistband.
    ease: float = 0.008  # Air between body and cloth, at the hips
    low_ease: float = 0.003  # and at the crotch.
    flare: float = 0.0  # What the hem gains over the widest part of the leg, as a radius.
    columns: int = 96
    step: float = 0.008  # Distance of the rows.


@dataclass
class Half:
    points: np.ndarray  # rows x columns x 3, the left half
    crotch: int  # the row where the leg begins
    band: int  # the row where the waistband ends


def middle_line(form, tree, cut):
    """The seam in the middle from the front of the waist down to the crotch, and the same
    for the back, with some air."""
    angles = np.radians(np.linspace(-35, 215, 400))  # From the front, down, to the back.
    ways = np.stack([np.zeros(400), -np.sin(angles), np.cos(angles)], axis=1)
    lowest = form.points[(np.abs(form.points[:, 0]) < 0.006) & ~form.is_arm & (form.points[:, 1] > -0.2), 1].min()
    centre = np.array([0.0015, lowest + 0.13, 0.03])
    radii = hull_radii(form.seen_from(tree, centre, ways, 0.5), angles)
    down = np.clip(np.sin(angles), 0, 1) ** 3
    line = centre + ways * (radii + cut.ease + (cut.low_ease - cut.ease) * down)[:, None]
    line[:, 0] = 0
    bottom = line[:, 1].argmin()
    top = line[bottom, 1] + cut.top
    front, back = line[:bottom + 1], line[bottom:][::-1]
    return [part[part[:, 1] <= top] for part in (front, back)]


def ring(form, tree, centre, ends, across, ease):
    """One row: a loop around `centre` through both `ends`, in the plane with `across`."""
    front, back = (end - centre for end in ends)
    out = across - centre
    out /= np.linalg.norm(out)
    up = np.cross(out, front - back + [0, 0, 0.01])  # They are one point at the crotch.
    up /= np.linalg.norm(up)
    ahead = np.cross(up, out)
    if ahead[2] < 0:
        ahead = -ahead

    def angle(way):
        return np.arctan2(way @ ahead, way @ out)

    first, last = angle(front), angle(back)
    first, last = (first if first > 0 else first + 2 * np.pi), (last if last < 0 else last - 2 * np.pi)
    angles = np.linspace(first, last, 241)
    ways = np.cos(angles)[:, None] * out + np.sin(angles)[:, None] * ahead
    inner = np.where(ways[:, 0] < -1e-6, (centre[0] + 0.004) / np.maximum(-ways[:, 0], 1e-6), 1.0)
    radii = form.seen_from(tree, centre, ways, np.minimum(inner, 0.45))
    radii = hull_radii(radii, angles) + ease
    return angles, ways, radii


def rounded(radii, times=12):
    """Without corners, all the way around."""
    ring = radii[:-1]
    for _ in range(times):
        ring = (np.roll(ring, 1) + 2 * ring + np.roll(ring, -1)) / 4
    return np.append(ring, ring[0])


def cut_half(form, cut):
    tree = form.left_without_arms()
    front, back = middle_line(form, tree, cut)
    rows = int(round(length_along(front)[-1] / cut.step)) + 1
    front, back = evenly(front, rows), evenly(back, rows)
    crotch = front[-1]
    leg_rows = int(round(cut.inseam / cut.step))
    shares = np.linspace(0, 1, rows)
    found = []
    for share, ahead, behind in zip(shares, front, back):
        # The plane of a row goes through the middle in front and behind, and through the side,
        # which goes down a little less. Its centre moves from the trunk into the leg.
        soft = share ** 2
        side = np.array([0.3, front[0, 1] + (crotch[1] + SIDE_RISE - front[0, 1]) * share, 0.02])
        centre = ahead + (behind - ahead) * 0.5
        centre += (side - centre) * (0.085 * soft + 0.002) / side[0]
        angles, ways, radii = ring(form, tree, centre, (ahead, behind), side, cut.ease)
        line = centre + ways * radii[:, None]
        # The ends are known, and the cloth near them goes there softly.
        for end, index in ((ahead, 0), (behind, -1)):
            near = np.exp(-(length_along(line if index == 0 else line[::-1]) / 0.035) ** 2)
            line += (end - line[index]) * (near if index == 0 else near[::-1])[:, None]
        line[:, 0] = np.maximum(line[:, 0], 0)
        found.append(evenly(line, cut.columns + 1))
    last, widest = found[-1], None
    for number in range(1, leg_rows + 1):
        share = number / leg_rows
        height = crotch[1] - cut.inseam * share
        centre = np.array([0.0, height, 0.0])
        leg = form.points[(np.abs(form.points[:, 1] - height) < 0.02) & (form.points[:, 0] > 0) & ~form.is_arm]
        centre[[0, 2]] = (leg.min(axis=0) + leg.max(axis=0))[[0, 2]] / 2
        angles = np.linspace(np.pi, -np.pi, cut.columns + 1)
        ways = np.stack([np.cos(angles), np.zeros(len(angles)), np.sin(angles)], axis=1)
        inner = np.where(ways[:, 0] < -1e-6, (centre[0] + 0.002) / np.maximum(-ways[:, 0], 1e-6), 1.0)
        radii = hull_radii(form.seen_from(tree, centre, ways, np.minimum(inner, 0.4)), angles) + cut.ease
        widest = radii if widest is None else np.maximum(radii + cut.flare * share, rounded(widest) - 0.0004)
        line = centre + ways * widest[:, None]
        line[:, 0] = np.maximum(line[:, 0], 0.003 * min(number / 3, 1))
        line = evenly(line, cut.columns + 1)
        tilt = last - last[0]  # The first rows of the leg still rise towards the side.
        mixed = np.clip(number * cut.step / 0.05, 0, 1)
        mixed = mixed * mixed * (3 - 2 * mixed)
        down = last + [0, height - crotch[1], 0]
        line = down * (1 - mixed) + line * mixed
        line[:, 1] = height + tilt[:, 1] * (1 - share)
        line[-1] = line[0] = (line[0] + line[-1]) / 2
        found.append(line)
    points = np.array(found)
    for _ in range(SMOOTHINGS):
        inner = points[1:-1, 1:-1]
        inner += (points[:-2, 1:-1] + points[2:, 1:-1] + points[1:-1, :-2] + points[1:-1, 2:] - 4 * inner) / 8
        seam = (points[rows - 1:, 0] + points[rows - 1:, -1]) / 2
        points[rows - 1:, 0] = points[rows - 1:, -1] = seam
    return Half(points, rows - 1, int(round(cut.band / cut.step)))
