"""Brings the legs closer to the tone of the rest, where a picture of skin has them much redder,
or the feet much paler, and lids that are painted dark closer to the cheeks. Knees, veins,
wrinkles and all that is fine stay."""
from dataclasses import dataclass

import numpy as np

BLOCKS = 128
WIDE = 4  # Blocks to each side that count as one tone.
AMOUNT = 0.8  # With 1 the legs get exactly the usual tone.

MIDDLE = 0.4831  # Where the left and the right half of the face meet in the picture.
# The middle of each, from the crown down and away from the middle of the face, and how far it goes.
LIDS = np.array([[0.8275, 0.0390], [0.0210, 0.0440]])
CHEEKS = np.array([[0.8780, 0.0520], [0.0160, 0.0180]])

LEGS = ("UpperLeg", "LowerLeg", "Foot", "Toes")
TRUNK = ("spine", "chest", "upperChest")


@dataclass
class Areas:
    """Where legs and trunk are, from 0 to 1 for each point of the skin."""
    faces: list
    uvs: np.ndarray
    legs: np.ndarray
    trunk: np.ndarray

    @classmethod
    def of(cls, faces, uvs, bones, weights):
        def share(names):
            return weights[:, [number for number, bone in enumerate(bones) if bone.endswith(names)]].sum(axis=1)

        return cls(faces, uvs, share(LEGS), share(TRUNK))


def past_edges(legs, skin, pixels=12):
    """Goes on outside the skin, as smaller pictures mix what lies beyond its edges into it."""
    wide = legs.copy()
    for _ in range(pixels):
        for axis in (0, 1):
            wide = np.maximum.reduce([wide, np.roll(wide, 1, axis), np.roll(wide, -1, axis)])
    return np.where(skin > 0, legs, wide)


def blurred(values, weights):
    """The average around each block, of those that count, and how many do."""
    def summed(grid):
        for axis in (0, 1):
            edges = [(WIDE, WIDE) if side == axis else (0, 0) for side in range(grid.ndim)]
            wide = np.pad(grid, edges)
            grid = sum(np.roll(wide, step, axis) for step in range(-WIDE, WIDE + 1)).take(
                np.arange(WIDE, WIDE + grid.shape[axis]), axis)
        return grid

    count = summed(weights)
    return summed(values * weights[..., None]) / np.maximum(count, 1e-6)[..., None], count


def enlarged(grid, size):
    at = np.clip((np.arange(size) + 0.5) / size * len(grid) - 0.5, 0, len(grid) - 1.001)
    low = at.astype(int)
    share = (at - low).astype(np.float32)
    rows = grid[low] * (1 - share)[:, None, None] + grid[low + 1] * share[:, None, None]
    return rows[:, low] * (1 - share)[None, :, None] + rows[:, low + 1] * share[None, :, None]


def evened(colors, legs, trunk, amount=AMOUNT):
    """A square picture of skin. The others say how much of each pixel belongs to the legs, and to
    the trunk, whose tone is the usual one."""
    size = len(colors)

    def small(grid):
        each = size // BLOCKS
        return grid.reshape(BLOCKS, each, BLOCKS, each, *grid.shape[2:]).mean(axis=(1, 3))

    usual = np.median(colors[::4, ::4][trunk[::4, ::4] > 0.99], axis=0)
    tone, count = blurred(small(colors), small(legs) > 0.5)
    change = np.where(count[..., None] > 0, (usual / np.maximum(tone, 0.01)) ** amount, 1).astype(np.float32)
    return (colors * (1 + (enlarged(change, size) - 1) * legs[..., None])).clip(0, 1)


def in_face(size, place):
    """1 around a place on both sides of a square picture of skin, and softly 0 further away."""
    at = (np.arange(size, dtype=np.float32) + 0.5) / size
    (down, away), (long, wide) = place
    far = np.hypot((at[None] - down) / long, (np.abs(at[:, None] - MIDDLE) - away) / wide)
    edge = ((1 - far) / 0.5).clip(0, 1)
    return edge * edge * (3 - 2 * edge)


def with_light_lids(colors, amount):
    size = len(colors)
    return evened(colors, in_face(size, LIDS), in_face(size, CHEEKS), amount)
