"""Weights for what hangs loose. There is no cloth that swings, so these only choose what
follows which bone."""
import numpy as np

from .rims import away_from

# How much of long hair stays with the shoulders, and how far below them, in metres.
LEFT_BEHIND, LIES_AFTER = 0.8, 0.12
# Hair so far from the skin hangs free, and hair so near to it lies on the skin.
LIES_ON, HANGS = 0.008, 0.03


def smooth(value):
    value = np.clip(value, 0, 1)
    return value * value * (3 - 2 * value)


def mixed(person, shares):
    """Weights from {bone: share for each point}."""
    names = person.maker.names
    count = len(next(iter(shares.values())))
    weights = np.zeros((count, len(names)))
    for bone, share in shares.items():
        weights[:, names.index(bone)] += share
    return weights


def hair_weights(person, points, weights):
    """Hair that lies on the skin moves with it, as at the nape. Where a bob hangs free it goes
    where the head goes, or its tips would be torn out of it. Hair that reaches below the
    shoulders, such as a plait, lies on them and follows the head only in part."""
    below = (person.bones["leftUpperArm"][1] - points[:, 1]) / LIES_AFTER
    if below.max() < 1:
        free = smooth((away_from(points, person.skin()) - LIES_ON) / (HANGS - LIES_ON))[:, None]
        return weights * (1 - free) + mixed(person, {"head": np.ones(len(points))}) * free
    share, half = smooth(below)[:, None] * LEFT_BEHIND, np.full(len(points), 0.5)
    return weights * (1 - share) + mixed(person, {"neck": half, "upperChest": half}) * share
