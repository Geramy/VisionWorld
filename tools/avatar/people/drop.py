"""How a shirt drops over the thighs. They push it in front when they rise, but behind and at
the sides it hangs: a thigh turns there without coming out. Where the sides are open, front and
back go their own ways."""
import numpy as np

from .hanging import smooth
from .hems import pieces

# The share of the skin below that cloth goes along with a thigh: behind, there at the sides,
# and at a seam between front and back.
BEHIND, BESIDE, SEAM = 0.5, 0.15, 0.6
TO_THE_SIDE = 0.7  # From this sine on cloth is at the side.
CLOSES = 0.05  # Metres above the end of an opening where front and back are one again.


def hanging(points, weights, faces, legs, hips):
    """`legs` and `hips` are the columns of these bones."""
    ahead, behind = halves(points, faces)
    if not ahead or not behind:
        return weights
    middle, half = centre(points[sorted(ahead | behind)])
    across, deep = ((points - middle) / half)[:, (0, 2)].T
    side = smooth((np.abs(across) / np.maximum(np.hypot(across, deep), 1e-6) - TO_THE_SIDE) / (1 - TO_THE_SIDE))
    sewn = points[sorted(ahead & behind), 1]
    seam = side * smooth((points[:, 1] - sewn.min()) / CLOSES + 0.5)
    share = np.ones(len(points))
    share[sorted(behind)] = (BEHIND + (BESIDE - BEHIND) * side)[sorted(behind)]
    share += (SEAM - share) * seam
    result = weights.copy()
    result[:, legs] *= share[:, None]
    result[:, hips] += weights[:, legs].sum(axis=1) * (1 - share)
    return result


def centre(points):
    low, high = points.min(axis=0), points.max(axis=0)
    return (low + high) / 2, (high - low) / 2


def halves(points, faces):
    """The points of the front and of the back, which are two pieces on the picture."""
    group = pieces((face[i][1], face[i - 1][1]) for face in faces for i in range(len(face)))
    place = {uv: point for face in faces for point, uv in face}
    large = sorted(({place[uv] for uv in piece} for piece in group), key=len)[-2:]
    middle = np.mean([points[sorted(piece), 2].mean() for piece in large])
    found = [set(), set()]
    for piece in large:
        found[int(points[sorted(piece), 2].mean() < middle)] |= piece
    return found
