"""Puts shorts together: two halves that are sewn in the middle and along the legs."""
import numpy as np

from .draping import Skin, drape
from .flat import laid_flat
from .panels import Panel, held, quads
from .trousers import cut_half
from .weave import Weave

MIRRORED = np.array([-1.0, 1.0, 1.0])
HANGS = 0.12  # Metres below the waistband from which shorts hang freely.
BESIDE = 0.0015  # Metres from the middle. Both legs touch, but do not become one.
SIDE = 0.47  # Where the seam at the side is: the front is a little narrower than the back.


def sewn_shorts(form, cut, cloth):
    """Points and panels of shorts after they fell."""
    half = cut_half(form, cut)
    rows, columns, _ = half.points.shape
    numbers = np.arange(2 * rows * columns).reshape(2, rows, columns)
    numbers[1, :half.crotch + 1, [0, -1]] = numbers[0, :half.crotch + 1, [0, -1]]
    numbers[:, half.crotch:, -1] = numbers[:, half.crotch:, 0]
    points = np.stack([half.points, half.points * MIRRORED])
    weave = Weave(cloth.larger)
    for number in (0, 1):
        weave.add_net(numbers[number], points[number], half.crotch)
    points = points.reshape(-1, 3)
    used, numbers = np.unique(numbers, return_inverse=True)
    numbers = numbers.reshape(2, rows, columns)
    now = np.searchsorted(used, np.arange(len(points))).clip(0, len(used) - 1)
    points = points[used]
    fixed = np.zeros(len(points))
    fixed[numbers[:, :half.band + 1].ravel()] = 1
    sides = side_of(numbers, half.crotch, points)

    def apart(places):
        places[:, 0] = np.where(sides * places[:, 0] < BESIDE * np.abs(sides), BESIDE * sides, places[:, 0])

    skin = Skin([form.near(points)], [fixed < 1])
    fallen = drape(points, weave, skin, cloth, fixed, now, limits=apart)
    return fallen, shorts_panels(points, numbers, half)


def side_of(numbers, crotch, points):
    """1 for the left half, -1 for the right one, 0 in the middle."""
    sides = np.zeros(len(points))
    sides[numbers[0, :, 1:-1].ravel()] = 1
    sides[numbers[1, :, 1:-1].ravel()] = -1
    legs = numbers[:, crotch + 1:].ravel()
    sides[legs] = np.sign(points[legs, 0])
    return sides


def shorts_panels(points, numbers, half):
    """Front and back of both legs, seen from outside."""
    side = int(round(SIDE * (numbers.shape[2] - 1)))
    found = []
    for whole, is_left in zip(numbers, (True, False)):
        for name, net in (("front", whole[:, :side + 1]), ("back", whole[:, side:][:, ::-1])):
            flat = laid_flat(points, quads(net), (net[0, -1], net[-1, -1]))[net]
            side_is_right = is_left == (name == "front")
            if (flat[0, -1, 0] > flat[0, 0, 0]) != side_is_right:
                flat = flat * [-1, 1]
            lines = {"side": flat[:, -1], "middle": flat[:half.crotch + 1, 0], "leg": flat[half.crotch:, 0],
                     "top": flat[0], "band": flat[half.band], "hem": flat[-1]}
            if not side_is_right:
                net, flat = net[:, ::-1], flat[:, ::-1]
            below = lines["band"][:, 1].min() - flat[..., 1]
            found.append(Panel(name, net, flat, lines, is_left, rows=(half.band, half.crotch),
                               pins=held(below, 0.01, HANGS)))
    return found
