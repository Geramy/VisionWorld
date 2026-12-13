"""Cuts the pieces of a shirt from flat cloth: half a front or back, and a sleeve."""
from dataclasses import dataclass

import numpy as np

from .nets import count_for, curve, filled, joined, line
from .outlines import evenly, length_along

STEP = 0.008  # Metres between the threads of the net.
HOLE = 27  # Points along half an arm hole.


@dataclass
class ShirtCut:
    length: float  # From the shoulder at the neck to the hem.
    sleeve: float = 0.19  # On top of the arm. Without it the shirt has none.
    ease: float = 0.08  # How much wider than the chest it is, as a share.
    waist_ease: float = None  # The same at the waist. Without it the sides go straight down.
    hem_ease: float = 0.06  # The same at the hem, against the hips
    neck_width: float = 0.075  # From the middle to the side of the neck.
    neck_drop: float = 0.085  # How far the neckline goes down in front
    neck_curve: float = 2.5  # 1 for a neckline like a V, more for a round one.
    neck_drop_back: float = 0.018  # and behind.
    sleeve_ease: float = 1.3  # Around the sleeve at the top and
    cuff: float = 1.2  # at its end, as a share of the arm.
    shoulder: float = 1.0  # How far the cloth goes from the neck to the end of the shoulder.
    flare: float = None  # How wide a dress is at the hem, in metres. From the waist on it widens.
    rib: float = 0.94  # The neckline is drawn in to this share.
    tucked: float = None  # Below this height over the crotch it lies close, under a waistband.
    collar: object = None  # See collar.py.
    vent: float = 0.0  # So far up from the hem the sides are open, in metres.


@dataclass
class Half:
    """The left half of a front or back on the table: x to the left side of the body, y up."""
    net: np.ndarray
    pit: int  # row where the arm hole ends
    shoulder: int  # column where the shoulder begins


def cut_half(size, cut, drop):
    chest = size.chest * (1 + cut.ease) / 4
    hem = size.hips * (1 + cut.hem_ease) / 4 if cut.flare is None else cut.flare / 4
    neck = np.array([size.neck[0], size.neck[1] + 0.004])
    tip = np.array([size.tip[0] + 0.004, size.tip[1] + 0.006])
    tip = neck + (tip - neck) * cut.shoulder
    pit = np.array([chest, size.pit[1] - 0.022])
    low = neck[1] - cut.length
    count = count_for([[0, neck[1] - cut.neck_drop], neck], STEP) + 1  # As many in front as behind.
    across = np.linspace(0, 1, 60)
    neckline = evenly(np.stack([neck[0] * across, neck[1] - drop * (1 - across ** cut.neck_curve)], axis=1), count)
    shoulder = line(neck, tip, count_for([neck, tip], STEP))
    top = joined(neckline, shoulder)
    hole = curve([tip, [tip[0] - 0.008, (tip[1] * 2 + pit[1]) / 3],
                  [tip[0] + (chest - tip[0]) * 0.28, pit[1] + (tip[1] - pit[1]) * 0.2], pit], HOLE)
    columns = len(top)
    middle = line([0, neck[1] - drop], [0, pit[1]], len(hole))
    upper = filled(top, line([0, pit[1]], pit, columns), middle, hole)
    down = count_for([[0, pit[1]], [0, low]], STEP)
    side = line(pit, [hem, low], down)
    if cut.flare is not None:
        waist = size.waist * (1 + cut.waist_ease) / 4
        side[:, 0] = flared(side[:, 1], (pit[1], chest), (size.waist_height, waist), (low, hem))
    elif cut.waist_ease is not None:
        much = np.interp(size.waist_height, [low, pit[1]], [hem, chest]) - size.waist * (1 + cut.waist_ease) / 4
        near = np.exp(-((side[:, 1] - size.waist_height) / 0.09) ** 2)
        side[:, 0] -= much * near * np.clip((pit[1] - side[:, 1]) / 0.05, 0, 1)
    lower = filled(upper[-1], line([0, low], [hem, low], columns), line([0, pit[1]], [0, low], down), side)
    return Half(np.concatenate([upper, lower[1:]]), len(hole) - 1, len(neckline) - 1)


def flared(heights, top, waist, hem):
    """The side of a dress: in to the waist, then softly outwards in a straight line."""
    found = np.interp(heights, [hem[0], waist[0], top[0]], [hem[1], waist[1], top[1]])
    for _ in range(12):
        found[1:-1] = (found[:-2] + 2 * found[1:-1] + found[2:]) / 4
    return found


def cut_sleeve(size, cut, hole):
    """The left sleeve: columns from the seam below in front over the top to the seam behind,
    rows from the cap to the cuff. x along the arm, y across it, with 0 on top."""
    edge = length_along(hole)[-1]
    wide, low, high = size.arm * cut.sleeve_ease / 2, 0.0, edge
    for _ in range(30):  # The cap is as long as the arm hole, so that nothing has to be drawn in.
        rise = (low + high) / 2
        cap = curve([[rise, wide], [rise * 0.88, wide * 0.74], [rise * 0.3, wide * 0.36], [0, 0]], len(hole))
        low, high = (rise, high) if length_along(cap)[-1] < edge else (low, rise)
    cap = np.concatenate([cap, (cap * [1, -1])[-2::-1]])
    cuff = size.arm * cut.cuff / 2
    end = np.stack([np.full(len(cap), cut.sleeve), np.linspace(cuff, -cuff, len(cap))], axis=1)
    share = np.linspace(0, 1, count_for([[0, 0], [cut.sleeve, 0]], STEP))[:, None, None]
    return cap[None] * (1 - share) + end[None] * share
