"""Where skin is wet, oily or thin, and which part of its picture is the face. All people share
the mesh of MakeHuman, so the same place of the picture is the same place of every body."""
import numpy as np

# The face lies on its side in the picture: u goes from the hair to the chin, and the left
# and the right half mirror each other at this v.
MIDDLE = 0.5169
# From the hairline to the chin and from ear to ear, as two corners (u, v).
FACE = np.array([[0.765, 0.365], [0.968, 0.669]])
# Places away from the middle: centre (u, away), radii and strength.
LIPS = ((0.9092, 0.0, 0.0125, 0.0205, 1.0),)
LID_RIMS = ((0.8385, 0.0350, 0.0030, 0.0160, 0.9), (0.8405, 0.0215, 0.0035, 0.0040, 1.0))
OILY = ((0.8660, 0.0, 0.030, 0.011, 1.0), (0.8740, 0.0140, 0.009, 0.008, 0.9), (0.7950, 0.0, 0.034, 0.050, 0.75),
        (0.8620, 0.0500, 0.018, 0.022, 0.45), (0.9450, 0.0, 0.014, 0.022, 0.6), (0.8300, 0.0350, 0.008, 0.018, 0.4))
# Ears, and weaker the cheeks, the tip of the nose and the chin, where blood shows.
THIN = ((0.8500, 0.1430, 0.027, 0.016, 1.0), (0.8760, 0.0500, 0.034, 0.034, 0.50), (0.8800, 0.0, 0.014, 0.016, 0.50),
        (0.9420, 0.0, 0.018, 0.024, 0.25))
# The inside of the mouth is a piece of its own in the corner of the picture.
MOUTH = np.array([[0.75, 0.855], [1.0, 1.0]])


def _spots(uvs, spots):
    """The strongest of soft spots at each place."""
    along, away = uvs[:, 0], np.abs(uvs[:, 1] - MIDDLE)
    found = np.zeros(len(uvs))
    for u, side, long, wide, strength in spots:
        far = np.hypot((along - u) / long, (away - side) / wide)
        edge = ((1.15 - far) / 0.35).clip(0, 1)
        found = np.maximum(found, strength * edge * edge * (3 - 2 * edge))
    return found


def _inside(uvs, box):
    return ((uvs >= box[0]) & (uvs <= box[1])).all(axis=1)


def marks(uvs):
    """How wet, how oily and how thin skin is at each place of MakeHuman's picture, 0 to 1."""
    wet = np.maximum(_spots(uvs, LIPS + LID_RIMS), _inside(uvs, MOUTH))
    return np.stack([wet, _spots(uvs, OILY), _spots(uvs, THIN)], axis=1)


def as_tints(uvs):
    """The marks in the place of a color, as PeopleShaderTypes.h wants them: white for plain
    skin. The file keeps square roots."""
    return (1 - marks(uvs)) ** 2


def is_face(uvs, triangles):
    return _inside(uvs, FACE)[triangles].all(axis=1)
