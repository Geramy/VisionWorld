"""Where a short beard grows, to be painted on the skin."""
import numpy as np

from .hanging import smooth


def beard_on(head, landmarks):
    """How dense it is at each point of the head, from 0 to 1."""
    at = {name: head.points[head.numbers == mark["point"]][0] for name, mark in landmarks.items()
          if (head.numbers == mark["point"]).any()}
    size = np.linalg.norm(at["left_mouth_corner"] - at["right_mouth_corner"]) / 0.0528
    x, y, z = np.abs(head.points[:, 0]), head.points[:, 1], head.points[:, 2]
    corner, lobe, chin = at["left_mouth_corner"], at["left_ear_lobe"], at["chin"]
    # The upper edge runs from the ear down to the corner of the mouth.
    along = np.clip((z - lobe[2]) / (corner[2] - lobe[2]), 0, 1)
    edge = lobe[1] + 0.012 * size + (corner[1] + 0.002 * size - lobe[1] - 0.012 * size) * np.sqrt(along)
    cheek = smooth((edge - y) / (0.010 * size) + 0.5) * smooth((z - lobe[2]) / (0.012 * size) + 0.3)
    cheek *= smooth((y - chin[1] + 0.022 * size) / (0.014 * size))
    lips = (at["upper_lip"] + at["lower_lip"]) / 2
    away = np.hypot(x / (0.030 * size), (y - lips[1]) / (0.0098 * size))
    moustache = smooth((at["nose_base"][1] + 0.001 * size - y) / (0.004 * size)) * smooth((0.036 * size - x) / (0.008 * size))
    moustache *= (z > corner[2] - 0.01 * size) * (y > lips[1])
    return np.maximum(cheek, moustache) * smooth((away - 0.95) / 0.12)
