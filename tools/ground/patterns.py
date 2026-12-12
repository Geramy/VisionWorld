"""Random patterns that repeat without a seam. Every pattern fills one square tile."""
import numpy as np

SIZE = 2048


def rng(seed):
    return np.random.default_rng(seed)


def _frequencies():
    along = np.fft.fftfreq(SIZE, 1.0 / SIZE)
    return np.hypot(along[:, None], along[None, : SIZE // 2 + 1])


def noise(seed, low, high, slope=1.0):
    """Waves between `low` and `high` per tile, with mean 0 and deviation 1. A
    larger `slope` makes the fine waves weaker."""
    waves = np.fft.rfft2(rng(seed).standard_normal((SIZE, SIZE)))
    frequency = np.maximum(_frequencies(), 1e-6)
    band = np.exp(-((low / frequency) ** 4)) * np.exp(-((frequency / high) ** 4))
    pattern = np.fft.irfft2(waves * band * frequency**-slope, s=(SIZE, SIZE))
    return ((pattern - pattern.mean()) / pattern.std()).astype(np.float32)


def blur(pattern, pixels):
    """Softens with a bell curve of that deviation."""
    keep = np.exp(-2.0 * (np.pi * _frequencies() * pixels / SIZE) ** 2)
    if pattern.ndim == 3:
        return np.stack([blur(pattern[..., i], pixels) for i in range(pattern.shape[2])], axis=2)
    return np.fft.irfft2(np.fft.rfft2(pattern) * keep, s=(SIZE, SIZE)).astype(np.float32)


def step(low, high, value):
    t = np.clip((value - low) / (high - low), 0.0, 1.0)
    return t * t * (3.0 - 2.0 * t)


def mix(a, b, share):
    share = share[..., None] if np.ndim(share) == 2 and (np.ndim(a) == 3 or np.shape(a) == (3,)) else share
    return np.asarray(a, np.float32) * (1.0 - share) + np.asarray(b, np.float32) * share


class Cells:
    """One random point in each square of a grid. For every pixel, the nearest point:
    `first` is its distance in squares, `second` that of the next one, `number` tells
    which one it is, and (`across`, `down`) leads from it to the pixel."""

    def __init__(self, seed, per_side, warp=None):
        random = rng(seed)
        self.per_side = per_side
        points = random.random((per_side, per_side, 2)).astype(np.float32)
        axis = (np.arange(SIZE, dtype=np.float32) + 0.5) * per_side / SIZE
        x = np.broadcast_to(axis[None, :], (SIZE, SIZE))
        y = np.broadcast_to(axis[:, None], (SIZE, SIZE))
        if warp is not None:
            x, y = x + warp[0] * per_side, y + warp[1] * per_side
        column, row = np.floor(x).astype(np.int32), np.floor(y).astype(np.int32)
        self.first = np.full((SIZE, SIZE), 9.0, np.float32)
        self.second = self.first.copy()
        self.number = np.zeros((SIZE, SIZE), np.int32)
        self.across, self.down = np.zeros_like(self.first), np.zeros_like(self.first)
        for rows in (-1, 0, 1):
            for columns in (-1, 0, 1):
                r, c = (row + rows) % per_side, (column + columns) % per_side
                point = points[r, c]
                dx, dy = x - column - columns - point[..., 0], y - row - rows - point[..., 1]
                distance = np.hypot(dx, dy)
                nearer = distance < self.first
                self.second = np.where(nearer, self.first, np.minimum(self.second, distance))
                self.first = np.where(nearer, distance, self.first)
                self.number = np.where(nearer, r * per_side + c, self.number)
                self.across, self.down = np.where(nearer, dx, self.across), np.where(nearer, dy, self.down)

    def value(self, seed, low=0.0, high=1.0):
        """A random number for each point."""
        return rng(seed).uniform(low, high, self.per_side**2).astype(np.float32)[self.number]

    def domes(self, seed, smallest, largest, share=1.0):
        """Round bumps around the points, 1 at the top and 0 outside. Sizes are in
        squares, and only a `share` of the points has a bump."""
        angle = self.value(seed, 0.0, np.pi)
        stretch = self.value(seed + 1, 1.0, 1.5)
        along = (self.across * np.cos(angle) + self.down * np.sin(angle)) * stretch
        aside = -self.across * np.sin(angle) + self.down * np.cos(angle)
        radius = self.value(seed + 2, 0.0, 1.0) ** 2 * (largest - smallest) + smallest
        inside = 1.0 - (along**2 + aside**2) / radius**2
        return np.sqrt(np.clip(inside, 0.0, 1.0)) * (self.value(seed + 3) < share), radius
