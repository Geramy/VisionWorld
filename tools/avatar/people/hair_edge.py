"""Lets hair end like hair: it gets thin and ragged where it grows out of the skin, single short
hairs stand on the skin before it, and the tips of a bob stay strands. All of it is in the
pictures, so it costs nothing while drawing. Runs inside Blender."""
import numpy as np
from mathutils.bvhtree import BVHTree

from .hair_strokes import Strokes
from .hairline import GROWS
from .hanging import smooth
from .pictures import drawn
from .rims import away_from, edges_of

# In metres: how far hair gets thinner towards its edge, and how far from the edge of the mesh
# that may be.
THIN, EDGE = 0.009, 0.03
# How far single hairs stand before the others, how long they are, and how many there are on a
# square centimetre where they are densest.
BEFORE, LONG, DENSE = 0.008, (0.005, 0.011), 130
# How far their directions differ, in radians, how thick they are in pixels, and how dark.
LEAN, THICK, DARK = 0.3, 0.55, 0.75
STEPS = 24
# The share of the edges of hair that does not count as its front.
FRONT = 0.75
# In metres: how far below the ear hair has become tips, how large ears are, and how far they stand off.
BELOW_EAR, EAR, OFF_HEAD = 0.03, 0.05, 0.004
# From this much to this much of a pixel, the tips of hanging hair turn from clear to solid.
TIPS = (0.16, 0.62)


def spread(values, reach):
    """The average of what is so many pixels around each, weighted towards the middle."""
    for axis in (0, 1, 0, 1):
        edges = [(reach + 1, reach) if side == axis else (0, 0) for side in (0, 1)]
        sums = np.cumsum(np.pad(values, edges, mode="edge"), axis=axis, dtype=np.float64)
        count = values.shape[axis]
        ends = np.arange(2 * reach + 1, 2 * reach + 1 + count)
        values = ((sums.take(ends, axis) - sums.take(ends - 2 * reach - 1, axis)) / (2 * reach + 1)).astype(np.float32)
    return values


def pixels_per_metre(part, size):
    """How large the picture of a part is drawn on it, usually."""
    corners = np.array([face[:3] for face in part.faces])
    points, uvs = part.points[corners[:, :, 0]], part.uvs[corners[:, :, 1]] * np.array(size[::-1])
    return np.median(np.linalg.norm(uvs[:, 1] - uvs[:, 0], axis=1) /
                     np.maximum(np.linalg.norm(points[:, 1] - points[:, 0], axis=1), 1e-6))


def rooted(hair, head):
    """Where hair grows out of the skin at its edge, from 0 to 1 for each of its points. Nowhere
    if it hangs over the forehead or stands around the head."""
    none = np.zeros(len(hair.points))
    ends = np.array(sorted({end[0] for edge in edges_of(hair)[0] for end in edge[:2]}), int)
    if not len(ends):
        return none
    tree = BVHTree.FromPolygons(head.points.tolist(), [[corner[0] for corner in face] for face in head.faces])
    gaps = np.array([tree.find_nearest(point)[3] for point in hair.points[ends]])
    ahead = hair.points[ends][:, 2]
    if np.median(gaps[ahead > np.quantile(ahead, FRONT)]) > GROWS:
        return none
    return smooth(1.5 - away_from(hair.points, hair.points[ends[gaps < GROWS]]) / EDGE)


def hanging(hair, ear):
    """Where the tips of a bob or of longer hair are, from 0 to 1 for each of its points."""
    return smooth((ear[1] - hair.points[:, 1]) / BELOW_EAR)


def on_ears(points, ear):
    """What stands off the head around the ears, where no hair grows, as 0 or 1."""
    near = np.hypot(points[:, 1] - ear[1], points[:, 2] - ear[2]) < EAR
    return (near & (np.abs(points[:, 0]) > np.abs(ear[0]) + OFF_HEAD)) * 1.0


def ragged(pixels, hair, roots):
    """Takes hair out of its picture near the edge, dark strands first."""
    size = pixels.shape[:2]
    reach = max(2, round(THIN * pixels_per_metre(hair, size) / 2))
    inside = np.clip(spread((pixels[:, :, 3] > 0.5).astype(np.float32), reach) * 2 - 1, 0, 1)
    light = pixels[:, :, :3].mean(axis=2)
    around = spread(light, 4)
    rank = np.clip((light - around) / np.maximum(around, 0.02) * 1.6 + 0.5, 0, 1)
    left = np.clip((inside * 1.5 + rank * 0.9 - 0.72) * 3, 0, 1)
    pixels[:, :, 3] *= 1 - drawn(hair.faces, hair.uvs, roots, size) * (1 - left)
    return pixels


def strands(pixels, hair, amounts):
    """Clears what lies between the tips of hanging hair, and fills the tips."""
    share = drawn(hair.faces, hair.uvs, amounts, pixels.shape[:2])
    clear = smooth((pixels[:, :, 3] - TIPS[0]) / (TIPS[1] - TIPS[0]))
    pixels[:, :, 3] += (clear - pixels[:, :, 3]) * share
    return pixels


def short_hairs(head, grown, skip, size, seed=1):
    """How much of each pixel of the skin is single hairs that stand before the others. `grown`
    and `skip` say for each point where hair is, and where none grows before it."""
    random, scale = np.random.default_rng(seed), pixels_per_metre(head, size)
    there = drawn(head.faces, head.uvs, grown, size)
    reach = max(2, round(BEFORE * scale / 2))
    near = spread((there > 0.5).astype(np.float32), reach)
    skin = drawn(head.faces, head.uvs, np.ones(len(head.points)) - skip, size)
    often = np.where(there > 0.5, 0.6, np.clip(near * 2, 0, 1) ** 2.2) * (near > 0.03) * (near < 0.95) * skin
    chosen = np.argwhere(random.random(size) < often * DENSE * 1e4 / scale ** 2)
    if not len(chosen):
        return np.zeros(size, np.float32)
    along = np.stack(np.gradient(near), axis=-1)[chosen[:, 0], chosen[:, 1]][:, ::-1]
    angle = np.arctan2(along[:, 1], along[:, 0]) + random.normal(0, LEAN, len(chosen))
    way = np.column_stack([np.cos(angle), np.sin(angle)])
    length = random.uniform(*LONG, len(chosen)) * scale
    place, strokes = chosen[:, ::-1] + 0.5, Strokes(size[1], size[0])
    for step in np.linspace(0, 1, STEPS):
        # Each begins with its thin tip and gets thicker towards the hair.
        strokes.dots(place + way * (length * step)[:, None], THICK * (0.35 + 0.65 * step))
    return strokes.picture((0, 0, 0))[:, :, 3] * DARK
