"""Paints single short hairs, as brows and lashes have, into a picture that starts clear."""
import numpy as np

FINER = 2  # Hairs are thinner than a pixel, so they are drawn larger first.


class Strokes:
    def __init__(self, wide, high):
        self.solid = np.zeros((high * FINER, wide * FINER), np.float32)

    def dots(self, places, radius):
        """Round dots at (x, y), counted in pixels of the finished picture."""
        radius = np.broadcast_to(radius * FINER, len(places))
        reach = int(np.ceil(radius.max())) + 1
        y, x = (grid.ravel() for grid in np.mgrid[-reach:reach + 1, -reach:reach + 1])
        places = places * FINER
        pixels = np.floor(places).astype(int)[:, None] + np.column_stack([x, y])
        far = np.linalg.norm(pixels + 0.5 - places[:, None], axis=2)
        high, wide = self.solid.shape
        np.maximum.at(self.solid, (pixels[..., 1].clip(0, high - 1), pixels[..., 0].clip(0, wide - 1)),
                      (radius[:, None] + 0.5 - far).clip(0, 1))

    def picture(self, color):
        """Rows of pixels, with how much of each is hair."""
        high, wide = (side // FINER for side in self.solid.shape)
        share = self.solid.reshape(high, FINER, wide, FINER).mean(axis=(1, 3))
        return np.dstack([np.broadcast_to(np.array(color, np.float32), (high, wide, 3)), share])
