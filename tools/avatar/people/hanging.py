"""Weights for what hangs loose. There is no cloth that swings, so these only choose what
follows which bone."""
import numpy as np

LEFT_BEHIND = 0.8  # How much of the longest hair stays with the shoulders.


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
    """Hair below the chin lies on the shoulders and follows the head only in part."""
    chin = person.skin()[person.maker.definition.landmarks["chin"]["point"], 1]
    shoulders = person.bones["leftUpperArm"][1]
    share = np.clip((chin - points[:, 1]) / (chin - shoulders), 0, 1) * LEFT_BEHIND
    half = np.full(len(points), 0.5)
    return weights * (1 - share[:, None]) + mixed(person, {"neck": half, "upperChest": half}) * share[:, None]
