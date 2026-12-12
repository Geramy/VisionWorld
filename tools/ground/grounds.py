"""The kinds of ground. Each function paints one square tile; see Surface."""
import numpy as np

from blades import Surface
from patterns import SIZE, Cells, blur, mix, noise, rng, step


def _warp(seed, low, high, amount):
    return amount * noise(seed, low, high, 1.5), amount * noise(seed + 1, low, high, 1.5)


def _pebbles(color, height, seed, per_side, smallest, largest, share, metres, hues):
    """Lays stones on the ground. The hues are the colours they may have."""
    cells = Cells(seed, per_side, _warp(seed + 50, 4, 60, 0.05 / per_side))
    domes, radius = cells.domes(seed + 1, smallest, largest, share)
    lift = domes * radius * metres / per_side * 0.55
    pick = np.asarray(hues, np.float32)[(cells.value(seed + 9) * len(hues)).astype(int).clip(0, len(hues) - 1)]
    stone = pick * (0.75 + 0.5 * cells.value(seed + 10))[..., None]
    stone = stone * (1.0 + 0.16 * noise(seed + 11, 60, 700, 0.4))[..., None]
    shown = step(0.02, 0.25, domes)
    ring = 1.0 - 0.45 * step(0.0, 1.0, blur((domes > 0).astype(np.float32), 5.0) * 1.6) * (1 - shown)
    return mix(color * ring[..., None], stone, shown), height + lift


STONES = [(0.30, 0.28, 0.25), (0.22, 0.19, 0.16), (0.40, 0.36, 0.30), (0.19, 0.19, 0.20), (0.33, 0.24, 0.17)]


def _earth(metres):
    crumbs = np.zeros((SIZE, SIZE), np.float32)
    tone = 0.18 * noise(101, 3, 30) + 0.16 * noise(102, 30, 900, 0.3)
    for i, per_side in enumerate((36, 90, 210)):
        cells = Cells(110 + 7 * i, per_side, _warp(140 + i, 6, 200, 0.25 / per_side))
        domes, _ = cells.domes(111 + 7 * i, 0.25, 0.75, 0.85)
        crumbs = np.maximum(crumbs, domes * metres / per_side * 0.34)
        tone = tone + 0.28 * domes * (cells.value(112 + 7 * i) - 0.35)
    height = crumbs + metres * (0.0035 * noise(103, 2, 12) + 0.0003 * noise(104, 60, 500, 0.8))
    return np.asarray((0.115, 0.075, 0.045), np.float32) * np.exp(tone)[..., None], height


def soil(metres=1.0):
    color, height = _earth(metres)
    color, height = _pebbles(color, height, 160, 26, 0.10, 0.42, 0.55, metres, STONES)
    color, height = _pebbles(color, height, 180, 80, 0.15, 0.40, 0.45, metres, STONES)
    surface = Surface(metres, color, height)
    random = rng(190)
    _straw(surface, 191, random, 170, metres)
    return surface


def _straw(surface, seed, random, count, metres):
    """Dry blades that lie flat."""
    tan = np.asarray((0.34, 0.26, 0.12)) * random.uniform(0.5, 1.15, (count, 1))
    surface.add_blades(seed, random.uniform(0, metres, (count, 2)), random.uniform(0, 2 * np.pi, count),
                       random.uniform(0.02, 0.075, count), random.uniform(0.0012, 0.003, count),
                       random.uniform(0.004, 0.012, count), tan, tan * 1.2)


def _sprout(surface, seed, count, metres, density, length, width, rise, clump, dry):
    """Grows blades in clumps where the `density` is high."""
    random = rng(seed)
    centres = random.uniform(0, metres, (count * 3 // clump, 2))
    pixel = (centres / metres * SIZE).astype(int) % SIZE
    centres = centres[random.random(len(centres)) < density[pixel[:, 1], pixel[:, 0]]]
    owner = random.integers(0, len(centres), count)
    spread = random.normal(0.0, length[1] * 0.16, (count, 2))
    roots = centres[owner] + spread
    # Blades lean away from the middle of their clump.
    angles = np.arctan2(spread[:, 1], spread[:, 0]) + random.normal(0.0, 0.9, count)
    vigour = random.uniform(0.0, 1.0, len(centres))[owner]
    lengths = length[0] + (length[1] - length[0]) * random.beta(2.0, 2.2, count) * (0.6 + 0.4 * vigour)
    hue = np.clip(random.normal(0.45, 0.2, count) + 0.35 * (vigour - 0.5), 0, 1)[:, None]
    root = np.asarray((0.045, 0.095, 0.018)) * (1 - hue) + np.asarray((0.115, 0.170, 0.030)) * hue
    tip = np.asarray((0.105, 0.215, 0.038)) * (1 - hue) + np.asarray((0.270, 0.330, 0.085)) * hue
    is_dry = (random.random(count) < dry)[:, None]
    straw = np.asarray((0.40, 0.33, 0.15))
    bright = random.uniform(0.75, 1.2, (count, 1))
    surface.add_blades(seed + 1, roots.astype(np.float32), angles.astype(np.float32),
                       lengths.astype(np.float32), random.uniform(*width, count).astype(np.float32),
                       (random.uniform(*rise, count) * (0.6 + 0.6 * vigour)).astype(np.float32),
                       (np.where(is_dry, straw * 0.55, root) * bright).astype(np.float32),
                       (np.where(is_dry, straw, tip) * bright).astype(np.float32))


def grass(metres=1.0):
    color, height = _earth(metres)
    color, height = _pebbles(color * 0.8, height, 260, 30, 0.12, 0.36, 0.35, metres, STONES)
    surface = Surface(metres, color, height)
    _straw(surface, 291, rng(290), 300, metres)
    density = step(-1.15, 0.1, noise(201, 3, 14))
    _sprout(surface, 210, 5200, metres, density * 0.8 + 0.2, (0.02, 0.06), (0.002, 0.0035), (0.004, 0.016), 14, 0.10)
    _sprout(surface, 220, 6200, metres, density, (0.04, 0.11), (0.0026, 0.0048), (0.015, 0.045), 18, 0.05)
    return surface


def wide(metres=8.0):
    """Soft ground from further away: lumps, hollows and speckles, without any shape
    that would look like a giant blade or stone."""
    lumps = np.zeros((SIZE, SIZE), np.float32)
    for i, per_side in enumerate((14, 31, 67)):
        cells = Cells(310 + 7 * i, per_side, _warp(340 + 2 * i, 4, 8 * per_side, 0.22 / per_side))
        domes, _ = cells.domes(311 + 7 * i, 0.45, 1.0, 0.9)
        lumps += blur(domes, SIZE / per_side / 12) * metres / per_side * 0.16
    height = lumps + metres * (0.0016 * noise(301, 10, 160, 1.0) + 0.0005 * noise(302, 100, 900, 0.5))
    tone = 0.13 * noise(303, 4, 60, 0.8) + 0.17 * noise(304, 50, 1000, 0.35)
    color = mix((0.152, 0.185, 0.055), (0.170, 0.185, 0.062), step(-1.5, 1.5, noise(305, 3, 40, 1.0)))
    return Surface(metres, color * np.exp(tone)[..., None], height)


def rock(metres=1.0):
    warp = _warp(401, 2, 60, 0.018)
    blocks, chips = Cells(410, 5, warp), Cells(420, 17, _warp(421, 4, 120, 0.008))
    height = np.zeros((SIZE, SIZE), np.float32)
    for cells, tilt, seed in ((blocks, 0.16, 430), (chips, 0.13, 440)):
        # Each piece is a plane that leans its own way.
        lean = cells.across * cells.value(seed, -1, 1) + cells.down * cells.value(seed + 1, -1, 1)
        height += metres / cells.per_side * (tilt * lean * 1.6 + 0.14 * cells.value(seed + 2))
    crack = 1 - step(0.0, 0.07, blocks.second - blocks.first + 0.012 * noise(450, 20, 200, 0.6))
    crack = np.maximum(crack, 0.55 * (1 - step(0.0, 0.10, chips.second - chips.first + 0.03 * noise(451, 30, 300, 0.6))))
    ridges = 1 - np.abs(noise(452, 5, 160, 1.45))
    height += metres * (0.008 * ridges + 0.0008 * noise(453, 40, 500, 0.9) - 0.022 * blur(crack, 2.0))
    tone = 0.16 * noise(454, 3, 40) + 0.09 * noise(455, 80, 1000, 0.3) + 0.22 * (blocks.value(456) - 0.5) + 0.16 * (chips.value(457) - 0.5)
    color = mix((0.25, 0.235, 0.215), (0.30, 0.25, 0.195), step(0.2, 1.8, noise(458, 3, 25)))
    color = color * np.exp(tone - 1.0 * crack)[..., None]
    lichen = step(1.1, 1.45, noise(459, 10, 160, 0.9)) * step(-0.2, 0.8, noise(460, 2, 8))
    color = mix(color, np.asarray((0.36, 0.37, 0.25)), 0.55 * lichen)
    return Surface(metres, color, height)


def sand(metres=1.0):
    across = np.arange(SIZE, dtype=np.float32)[None, :] / SIZE
    down = np.arange(SIZE, dtype=np.float32)[:, None] / SIZE
    phase = 11 * down + 2 * across + 0.16 * noise(501, 2, 9, 1.5) + 0.018 * noise(502, 9, 50, 1.0)
    ripple = np.sin(2 * np.pi * phase)
    ripple = ripple + 0.35 * np.sin(4 * np.pi * phase + 0.9)
    grains = Cells(510, 330)
    domes, _ = grains.domes(511, 0.35, 0.8)
    height = metres * (0.0042 * ripple * (0.75 + 0.25 * noise(503, 2, 6)) + 0.0007 * noise(504, 8, 120, 1.2) + 0.0004 * domes)
    tone = 0.05 * ripple + 0.07 * noise(505, 3, 30) + 0.10 * noise(506, 200, 1000, 0.0) + 0.34 * (grains.value(512) - 0.5)
    color = np.asarray((0.60, 0.49, 0.32), np.float32) * np.exp(tone)[..., None]
    dark = step(0.90, 0.93, grains.value(513))
    color = mix(color, (0.20, 0.15, 0.11), 0.75 * dark)
    shells = [(0.80, 0.76, 0.68), (0.74, 0.62, 0.50), (0.42, 0.36, 0.30), (0.55, 0.50, 0.44)]
    color, height = _pebbles(color, height, 520, 24, 0.05, 0.17, 0.2, metres, shells)
    color, height = _pebbles(color, height, 540, 90, 0.10, 0.30, 0.10, metres, shells)
    return Surface(metres, color, height)


def snow(metres=1.0):
    across = np.arange(SIZE, dtype=np.float32)[None, :] / SIZE
    down = np.arange(SIZE, dtype=np.float32)[:, None] / SIZE
    # Wind lays low waves, steeper on the side away from it.
    phase = 2 * np.pi * (4 * across + 2 * down + 0.17 * noise(602, 2, 10, 1.5))
    waves = np.sin(phase + 0.45 * np.sin(phase)) * (0.5 + 0.5 * step(-1.0, 1.0, noise(606, 2, 6)))
    clumps = Cells(610, 70, _warp(611, 4, 100, 0.004))
    domes, _ = clumps.domes(612, 0.12, 0.5, 0.12)
    height = metres * (0.006 * noise(601, 2, 10, 1.8) + 0.0045 * waves + 0.0012 * domes
                       + 0.0006 * noise(603, 12, 160, 1.3) + 0.00007 * noise(607, 150, 700, 0.2))
    tone = 0.012 * waves + 0.035 * noise(604, 150, 900, 0.1)
    color = np.asarray((0.80, 0.85, 0.92), np.float32) * np.exp(tone)[..., None]
    return Surface(metres, color, height)
