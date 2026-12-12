"""Two plain rows of teeth. MakeHuman's own teeth have so many small faces that thinning
them leaves gaps and points, and their picture looks blue in daylight."""
import numpy as np

from .assets import Material
from .parts import Part, normals_of

# The corners of the box around MakeHuman's teeth in the standard body, where the rows
# below were measured, in metres.
BOX = np.array([[-0.0313, 1.5367, 0.0577], [0.0313, 1.5872, 0.1329]])
# For each row: bone, half of its width, its back and front, where the teeth end and
# where the gums do.
ROWS = (("head", 0.0290, 0.088, 0.1290, 1.5685, 1.5790, 1.5835), ("jaw", 0.0275, 0.088, 0.1270, 1.5700, 1.5620, 1.5565))
WIDEST = np.radians(88)
STEPS = 28
# Across a row, from the gums in front over the edge to the back: how far inwards, how
# high between the edge of the gums (0) and of the teeth (1), and the place in the picture.
ACROSS = ((0.0006, -1.0, 0.0), (0.0, -0.05, 0.28), (-0.0005, 0.35, 0.5), (0.0002, 0.8, 0.78), (0.0012, 1.0, 0.9),
          (0.0030, 0.97, 0.94), (0.0052, 0.1, 1.0))
TEETH = 14
WHITE, GUMS, BETWEEN = (0.93, 0.89, 0.80), (0.70, 0.36, 0.34), (0.70, 0.62, 0.52)


def rows_of_teeth(points, names):
    """`points` are those of MakeHuman's teeth on this person."""
    box = np.array([points.min(axis=0), points.max(axis=0)])
    scale = (box[1] - box[0]) / (BOX[1] - BOX[0])
    places, faces, uvs, weights = [], [], [], []
    for bone, width, back, front, edge, gums, end in ROWS:
        first = len(places)
        for step in range(STEPS + 1):
            angle = WIDEST * (2 * step / STEPS - 1)
            for inwards, high, v in ACROSS:
                y = gums + (edge - gums) * high if high >= 0 else end
                places.append(((width - inwards) * np.sin(angle), y, back + (front - back - inwards) * np.cos(angle)))
                uvs.append((step / STEPS, v))
                weights.append([name == bone for name in names])
        wide = len(ACROSS)
        for step in range(STEPS):
            for side in range(wide - 1):
                a = first + step * wide + side
                face = [a, a + wide, a + wide + 1, a + 1]
                faces.append([(corner, corner) for corner in (face if bone == "jaw" else face[::-1])])
    places = (np.array(places) - BOX[0]) * scale + box[0]
    return Part("Teeth", places, normals_of(places, faces), faces, np.array(uvs), np.array(weights, float),
                Material(pixels=picture()))


def picture(wide=256, high=64):
    """Gums, then teeth with a soft shadow between them."""
    u, v = np.meshgrid((np.arange(wide) + 0.5) / wide, (np.arange(high) + 0.5) / high)
    # The teeth seem narrower at the sides, because the row bends away.
    from_side = np.abs((u * TEETH) % 1 - 0.5) * 2
    gap = np.clip((from_side - 0.82) / 0.18, 0, 1) ** 2 * 0.6
    gum_line = 0.30 + 0.05 * from_side ** 2
    pink = np.clip((gum_line - v) / 0.04 + 0.5, 0, 1)[..., None]
    tooth = np.array(WHITE) * (1 - gap[..., None]) + np.array(BETWEEN) * gap[..., None]
    color = tooth * (1 - pink) + np.array(GUMS) * pink
    return np.dstack([color, np.ones((high, wide))]).astype(np.float32)
