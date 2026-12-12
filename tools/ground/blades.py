"""Blades of grass, painted one over the other as seen from above."""
import numpy as np

from patterns import SIZE, rng, step

STEPS_ALONG = 224
STEPS_ACROSS = 9


class Surface:
    """What is seen from above: colour, height in metres and the slopes of the ground
    across and down the tile."""

    def __init__(self, metres, color, height, shade=None):
        self.metres = metres
        self.color = np.broadcast_to(color, (SIZE, SIZE, 3)).astype(np.float32).copy()
        self.height = np.broadcast_to(height, (SIZE, SIZE)).astype(np.float32).copy()
        pixel = metres / SIZE
        self.slope_x = (np.roll(self.height, -1, 1) - np.roll(self.height, 1, 1)) / (2 * pixel)
        self.slope_y = (np.roll(self.height, -1, 0) - np.roll(self.height, 1, 0)) / (2 * pixel)
        self.shade = np.ones((SIZE, SIZE), np.float32) if shade is None else shade

    def add_blades(self, seed, roots, angles, lengths, widths, rises, colors, tips):
        """Every argument has one row for each blade, with lengths in metres. A blade
        bends to one side, climbs to its `rise` and hangs down again at its tip."""
        random = rng(seed)
        count = len(roots)
        along = np.linspace(0.0, 1.0, STEPS_ALONG, dtype=np.float32)[None, :, None]
        across = np.linspace(-1.0, 1.0, STEPS_ACROSS, dtype=np.float32)[None, None, :]
        bend = random.normal(0.0, 0.55, count).astype(np.float32)[:, None, None]
        turn = angles[:, None, None] + bend * along
        length, width, rise = (v[:, None, None] for v in (lengths, widths, rises))
        half = 0.5 * width * np.minimum(1.0, 0.55 + 2.0 * along) * np.sqrt(np.clip(1.0 - along**3, 0, 1))
        x = roots[:, 0, None, None] + np.cos(angles[:, None, None] + bend * along * 0.5) * along * length - np.sin(turn) * across * half
        y = roots[:, 1, None, None] + np.sin(angles[:, None, None] + bend * along * 0.5) * along * length + np.cos(turn) * across * half
        arch = np.sin(np.pi * np.minimum(along * 0.72, 1.0))
        height = rise * arch + 0.002 - 0.1 * half * np.abs(across)
        climb = rise / length * np.pi * 0.72 * np.cos(np.pi * along * 0.72)
        fold = across * 0.75
        slope_x = np.cos(turn) * climb - np.sin(turn) * -fold
        slope_y = np.sin(turn) * climb + np.cos(turn) * -fold

        shape = height.shape
        tint = colors[:, None, None, :] * (1 - along[..., None]) + tips[:, None, None, :] * along[..., None]
        rib = 1.0 + 0.22 * (1 - step(0.0, 0.35, np.abs(across)))
        tint = np.broadcast_to(tint * rib[..., None], (*shape, 3)).reshape(-1, 3)
        pixel_x = np.floor(x / self.metres * SIZE).astype(np.int64) % SIZE
        pixel_y = np.floor(y / self.metres * SIZE).astype(np.int64) % SIZE
        index = (pixel_y * SIZE + pixel_x).ravel()
        order = np.argsort(height, axis=None)
        order = order[height.ravel()[order] > self.height.ravel()[index[order]]]
        index = index[order]
        self.height.ravel()[index] = height.ravel()[order]
        self.color.reshape(-1, 3)[index] = tint[order]
        self.slope_x.ravel()[index] = np.broadcast_to(slope_x, shape).ravel()[order]
        self.slope_y.ravel()[index] = np.broadcast_to(slope_y, shape).ravel()[order]
