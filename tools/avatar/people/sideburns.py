"""Gives hair that reaches from the temple to the ear in one flat piece a sideburn."""
import numpy as np

from .hanging import smooth
from .pictures import fill

# In metres: from the eye up to where the hairline is left alone, how far the sideburn
# reaches from the ear to the front and below the eye, and how gradually the hair ends.
LEFT_ALONE, WIDE, LOW, GRADUAL = 0.045, 0.024, 0.030, 0.010


def sideburns(points, eye, ear, elsewhere):
    """How much hair belongs to each point in front of the ears, from 0 to 1."""
    x, y, z = np.abs(points[:, 0]), points[:, 1], points[:, 2]
    up, down = np.clip((y - eye[1]) / LEFT_ALONE, 0, 1), np.clip((eye[1] - y) / LOW, 0, 1)
    front = ear[2] + WIDE * (1 - 0.45 * down) + (eye[2] - ear[2] - WIDE) * up ** 1.5
    amount = smooth((front - z) / GRADUAL + 0.5) * smooth((y - eye[1] + LOW) / GRADUAL + 0.5)
    here = (x > 0.6 * ear[0]) & (z > ear[2]) & (y < eye[1] + LEFT_ALONE) & (y > eye[1] - 2 * LOW)
    return np.where(here, amount, elsewhere)


def cut(pixels, hair, amounts):
    """Takes hair out of its picture. Dark strands go first, so that the edge is as ragged
    as hair."""
    high, wide = pixels.shape[:2]
    gone = np.zeros((high, wide), np.float32)
    for face in hair.faces:
        for corners in ((face[0], face[i], face[i + 1]) for i in range(1, len(face) - 1)):
            values = 1 - amounts[[point for point, _ in corners]]
            if values.max() > 0:
                fill(gone, hair.uvs[[uv for _, uv in corners]] * [wide, high], values)
    light = pixels[:, :, :3].mean(axis=2)
    order = light[gone > 0].argsort().argsort() / max((gone > 0).sum(), 1)
    rank = np.zeros_like(gone)
    rank[gone > 0] = order
    pixels[:, :, 3] *= np.clip((rank * 0.8 + 0.2 - gone) * 8 + 0.5, 0, 1) * (gone < 0.98)
    return pixels
