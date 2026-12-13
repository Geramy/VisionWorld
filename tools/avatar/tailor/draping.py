"""Lets cloth fall over a body, so that its folds are real ones.

Threads are held at their length between all neighbours, many times in small steps of time.
Runs inside Blender, for its search for the closest place on the body."""
from dataclasses import dataclass

import numpy as np

from .weave import BENDING, FOLDING, SLANTING, STRAIGHT, grouped


@dataclass
class Cloth:
    """How a fabric behaves. All but three say how readily it gives way: 0 is stiff, and 1
    hardly resists."""
    larger: float = 0.006  # The cloth is so much larger than its first form and makes folds.
    seconds: float = 2.2
    shear: float = 0.9
    bend: float = 0.75  # Over two points
    fold: float = 0.6  # and over four, which decides how wide the folds are.
    slide: float = 0.6  # What is left of its way along the skin: 0 sticks.
    sway: float = 0.0  # How hard the cloth is moved before it comes to rest, in m/s2.


STEP = 1 / 360  # Seconds.
GRAVITY = np.array([0.0, -9.81, 0.0])
CLOSE = 0.0035  # Metres between cloth and skin.
DEEPEST = 0.05  # What lies deeper in the skin than this is on the other side of an arm.
DAMPING = 2.5  # For each second.
TIGHT = 4  # Times in each step that threads get their length back.
REST = 0.8  # Seconds at the end in which nothing moves the cloth.
LOOK = 4  # Steps until the closest places on the skin are looked up again.


class Threads:
    """Pairs of points in groups in which no point comes twice."""

    def __init__(self, pairs, lengths, gives):
        self.gives = gives
        self.groups = [(pairs[group, 0], pairs[group, 1], lengths[group]) for group in grouped(pairs)]

    def pull(self, places, loose, only_apart=False, share_of_length=1.0):
        for a, b, length in self.groups:
            way = places[b] - places[a]
            now = np.sqrt(np.einsum("ij,ij->i", way, way)) + 1e-12
            missing = now - length * share_of_length
            if only_apart:
                missing = np.minimum(missing, 0)
            move = way * (missing / now * (1 - self.gives) / np.maximum(loose[a] + loose[b], 1e-9))[:, None]
            places[a] += move * loose[a, None]
            places[b] -= move * loose[b, None]


class Skin:
    """The body that cloth lies on. `trees` are searched for the points in each of `masks`."""

    def __init__(self, trees, masks):
        self.parts = [(tree, np.nonzero(mask)[0]) for tree, mask in zip(trees, masks) if mask.any()]

    def look(self, places):
        self.near, self.out = np.zeros_like(places), np.zeros_like(places)
        for tree, points in self.parts:
            found = [tree.find_nearest(place)[:2] for place in places[points].tolist()]
            self.near[points] = [place for place, _ in found]
            self.out[points] = [normal for _, normal in found]

    def push(self, places, before, loose, slide):
        deep = CLOSE - np.einsum("ij,ij->i", places - self.near, self.out)
        meets = (deep > 0) & (deep < DEEPEST) & (loose > 0)
        places[meets] += self.out[meets] * deep[meets, None]
        places[meets] = before[meets] + (places[meets] - before[meets]) * slide


def swaying(now, seconds):
    """Which way the cloth is moved: around once, and then it comes to rest. Without it, cloth
    looks ironed."""
    share = now / (seconds - REST)
    if share >= 1:
        return np.zeros(3)
    return np.array([np.sin(2 * np.pi * share), 0.0, 0.7 * np.cos(2 * np.pi * share)]) * np.sin(np.pi * share)


def drape(places, weave, skin, cloth, fixed=None, now=None, sewn=None, limits=None):
    """Where the points are after the cloth fell. `fixed` says how much each stays where it is.
    `sewn` are pairs that are drawn together first, before the cloth has any weight, and
    `limits` changes the places after each step."""
    loose = 1.0 - (np.zeros(len(places)) if fixed is None else fixed)
    stiff = [Threads(*weave.pairs(FOLDING, now), cloth.fold), Threads(*weave.pairs(BENDING, now), cloth.bend)]
    slanting, straight = Threads(*weave.pairs(SLANTING, now), cloth.shear), Threads(*weave.pairs(STRAIGHT, now), 0.0)
    seams = None
    if sewn is not None:
        seams = Threads(sewn, np.linalg.norm(places[sewn[:, 0]] - places[sewn[:, 1]], axis=1), 0.3)
    places, speeds = places.copy(), np.zeros_like(places)
    steps = int(cloth.seconds / STEP)
    for step in range(steps):
        before = places.copy()
        if seams is None:
            speeds += (GRAVITY + cloth.sway * swaying(step * STEP, cloth.seconds)) * STEP * loose[:, None]
        places += speeds * STEP
        for threads in stiff:
            threads.pull(places, loose, only_apart=True)
        slanting.pull(places, loose)
        for _ in range(TIGHT):
            straight.pull(places, loose)
            if seams is not None:
                seams.pull(places, loose, share_of_length=max(1 - 1.25 * step / steps, 0))
        if step % LOOK == 0:
            skin.look(places)
        skin.push(places, before, loose, cloth.slide)
        if limits is not None:
            limits(places)
        speeds = (places - before) / STEP * (1 - (DAMPING if seams is None else 8 * DAMPING) * STEP)
    return places
