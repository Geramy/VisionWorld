"""Cloth from close by: threads, dye and prints. Pictures in shares of the light."""
import numpy as np

TWILL = 0.0017  # Metres between two lines. Real ones are closer, but a picture would lose them.

def noise(places, size, chance):
    """Soft random values with a period of `size` metres (one number, or one for each axis)."""
    at = places / np.asarray(size)
    grid = chance.normal(size=(int(np.ptp(at[:, 1])) + 3, int(np.ptp(at[:, 0])) + 3))
    at = at - at.min(axis=0)
    whole = at.astype(int)
    part = at - whole
    part = part * part * (3 - 2 * part)
    x, y = whole.T
    low = grid[y, x] * (1 - part[:, 0]) + grid[y, x + 1] * part[:, 0]
    top = grid[y + 1, x] * (1 - part[:, 0]) + grid[y + 1, x + 1] * part[:, 0]
    return low * (1 - part[:, 1]) + top * part[:, 1]


def twill(places, chance):
    """Cotton twill: fine lines on a steep diagonal, as close as the picture can hold them, and
    a dye that is not quite even. Returns light and height."""
    across = places @ np.array([0.89, -0.45])
    uneven = noise(places, 0.004, chance) * 0.35
    lines = np.sin(2 * np.pi * across / TWILL + uneven)
    grain = chance.normal(size=len(places))
    dye = noise(places, 0.035, chance) * 0.6 + noise(places, 0.009, chance) * 0.4
    return 1 + 0.022 * lines + 0.018 * grain + 0.014 * dye, 0.000014 * lines


def plain(places, chance):
    """Thin, smooth cloth such as that of swim shorts."""
    threads = noise(places, (0.0012, 0.015), chance) + noise(places, (0.015, 0.0012), chance)
    return 1 + 0.015 * threads + 0.01 * noise(places, 0.02, chance), 0.00003 * threads


def lycra(places, chance):
    """Swimwear: very fine ribs with a soft shine."""
    ribs = np.sin(2 * np.pi * places[:, 0] / 0.0015)
    return 1 + 0.012 * ribs + 0.008 * chance.normal(size=len(places)), 0.000012 * ribs


def jersey(places, chance):
    """Knitted cotton: fine upright ribs of loops, and a soft unevenness."""
    ribs = np.sin(2 * np.pi * places[:, 0] / 0.0017 + 0.3 * noise(places, 0.003, chance))
    soft = noise(places, 0.02, chance)
    return 1 + 0.022 * ribs + 0.02 * chance.normal(size=len(places)) + 0.008 * soft, 0.00002 * ribs
