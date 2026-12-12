"""Weights for what hangs loose. There is no cloth that swings, so these only choose what
follows which bone."""
import numpy as np

LEFT_BEHIND = 0.8  # How much of the longest hair stays with the shoulders.
# How much of the hem of a long skirt follows the lower legs. In front, so that it hangs
# down when somebody sits. Behind only a little, or it stands out like a board when a foot
# swings up.
FRONT, BEHIND = 0.7, 0.2
STILL = 0.15  # How much of the back of a skirt stays with the hips.
# From the middle to this share of the distance between the legs, both legs pull.
BAND = 1.6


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


def skirt_weights(person, points, weights):
    """Wide and even, so that neighbouring points never part."""
    bones = person.bones
    hip, knee, ankle = (bones["left" + name] for name in ("UpperLeg", "LowerLeg", "Foot"))
    left = smooth(points[:, 0] / (2 * BAND * hip[0]) + 0.5)
    front = smooth((points[:, 2] - hip[2]) / 0.16 + 0.5)
    shin = (BEHIND + (FRONT - BEHIND) * front) * smooth((knee[1] + 0.08 - points[:, 1]) / (knee[1] + 0.08 - ankle[1]))
    still = STILL * (1 - front)
    thigh = 1 - still - shin
    shares = {"hips": still}
    for side, share in (("left", left), ("right", 1 - left)):
        shares |= {side + "UpperLeg": thigh * share, side + "LowerLeg": shin * share}
    hanging = smooth((hip[1] + 0.06 - points[:, 1]) / 0.22)[:, None]
    return weights * (1 - hanging) + mixed(person, shares) * hanging
