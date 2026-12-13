"""Fine color for faces: pores, small spots and uneven blood. Pictures of skin have about half a
millimetre for each pixel there, and the face has room for twice as much in a picture of its own.
The mean color stays, as whoever chooses another skin changes that."""
import hashlib

import numpy as np

from packing.skin_marks import FACE, marks

# How strong each is, as a share of the color.
BLOOD, GRAIN, PORES, SPOTS = 0.038, 0.017, 0.105, 0.09
# Lengths in metres: patches of blood from the smallest to the largest, grain, pores, and spots.
PATCHES, FINE, PORE, SPOT = (0.0015, 0.0045), 0.00035, 0.00022, (0.0004, 0.0009)
# For each square metre: pores on the cheeks, how many more where skin is oily, and spots.
PORES_THERE, MORE_PORES, SPOTS_THERE = 25e4, 30e4, 0.25e4
EVEN = 0.005  # Over this length the mean color stays.
EDGE = 0.008  # It fades out so far from where the rest of the head begins.
OWN = 0.035  # Where the picture has so much contrast of its own, half is enough.


class Blur:
    """Smooths pictures whose pixels have the lengths `steps`, from row to row and from column to column."""

    def __init__(self, shape, steps):
        self.shape = shape
        rows, columns = np.fft.fftfreq(shape[0], steps[0]), np.fft.rfftfreq(shape[1], steps[1])
        self.waves = (2 * np.pi) ** 2 * (rows[:, None] ** 2 + columns[None] ** 2) / 2

    def __call__(self, picture, metres):
        return np.fft.irfft2(np.fft.rfft2(picture) * np.exp(-self.waves * metres**2), self.shape)


def _strewn(chance, random, blur, metres, steps):
    """Soft dots, 1 in the middle of most. `chance` is how many there are for each square metre."""
    dots = (random.random(chance.shape) < chance * steps[0] * steps[1]) * random.uniform(0.35, 1.0, chance.shape)
    return (blur(dots, metres) * 2 * np.pi * metres**2 / (steps[0] * steps[1])).clip(0, 1)


def _evenly(noise):
    return noise / noise.std()


def with_fine_color(pixels, first, last, metres):
    """`pixels` is the part of a picture between two corners (u, v), and `metres` how long a whole
    picture is on the face, along u and v."""
    shown = pixels.astype(float) / 255
    side = len(shown)
    steps = (metres * (last - first))[::-1] / side
    random = np.random.default_rng(int.from_bytes(hashlib.sha256(pixels.tobytes()).digest()[:8], "big"))
    blur = Blur(shown.shape[:2], steps)
    at = (np.arange(side) + 0.5) / side
    uvs = np.stack(np.meshgrid(*(first + at[:, None] * (last - first)).T), axis=-1).reshape(-1, 2)
    wet, oily, thin = marks(uvs).T.reshape(3, side, side)

    blood = sum(_evenly(blur(random.normal(size=wet.shape), length)) for length in PATCHES) / 2
    grain = _evenly(blur(random.normal(size=wet.shape), FINE))
    pores = _strewn(PORES_THERE + MORE_PORES * oily, random, blur, PORE, steps)
    spots = sum(_strewn(np.full(wet.shape, SPOTS_THERE / 2), random, blur, length, steps) for length in SPOT)
    red = BLOOD * (0.6 + thin) * blood
    dark = GRAIN * grain + PORES * (0.6 + 0.4 * oily) * pores + SPOTS * spots
    change = np.stack([0.5 * red - 0.65 * dark, -0.6 * red - dark, -0.5 * red - 1.15 * dark], axis=2)

    bright = shown.mean(axis=2)
    own = np.sqrt(blur((bright - blur(bright, EVEN / 2)) ** 2, EVEN / 2).clip(0)) / bright.clip(0.5)
    from_edge = (np.minimum(uvs - FACE[0], FACE[1] - uvs) * metres).min(axis=1).reshape(side, side)
    share = (from_edge / EDGE).clip(0, 1) * (1 - wet).clip(0, 1) / (1 + (own / OWN) ** 2)
    change *= share[..., None]
    for channel in range(3):
        change[..., channel] -= blur(change[..., channel], EVEN)
    return (shown * (1 + change) * 255).round().clip(0, 255).astype(np.uint8)
