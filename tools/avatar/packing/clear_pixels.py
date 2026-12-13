"""Prepares the colors of see-through pictures."""
import io

import numpy as np
from PIL import Image


def with_color_everywhere(data):
    """Gives clear pixels the color of what is near them. Otherwise theirs, which is often
    black, gets into the edges as soon as the picture is made smaller."""
    picture = np.asarray(Image.open(io.BytesIO(data)).convert("RGBA"), np.float32) / 255
    steps = [np.dstack([picture[..., :3] * picture[..., 3:], picture[..., 3:]])]
    while min(steps[-1].shape[:2]) > 1:
        fine = steps[-1]
        steps.append((fine[::2, ::2] + fine[1::2, ::2] + fine[::2, 1::2] + fine[1::2, 1::2]) / 4)
    color = steps[-1][..., :3] / np.maximum(steps[-1][..., 3:], 1e-6)
    for fine in reversed(steps[:-1]):
        wide = color.repeat(2, axis=0).repeat(2, axis=1)
        share = np.minimum(fine[..., 3:] * 4, 1)
        color = fine[..., :3] / np.maximum(fine[..., 3:], 1e-6) * share + wide * (1 - share)
    filled = np.dstack([color, picture[..., 3:]]).clip(0, 1) * 255 + 0.5
    file = io.BytesIO()
    Image.fromarray(filled.astype(np.uint8), "RGBA").save(file, "PNG")
    return file.getvalue()
