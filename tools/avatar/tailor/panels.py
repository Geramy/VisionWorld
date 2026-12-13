"""The panels of a garment: which points each has, how it lies flat and which line of it is
which. All are seen from outside: rows go down, columns to the right."""
from dataclasses import dataclass, field

import numpy as np

from .sewing import soft

BORDER = 0.008  # Metres of picture around each panel.


@dataclass
class Panel:
    name: str
    net: np.ndarray  # rows x columns: numbers of points
    flat: np.ndarray  # rows x columns x 2, in metres
    lines: dict  # name -> places in metres
    is_left: bool = True  # of the body
    rows: tuple = ()  # Those that the simple mesh must have,
    columns: tuple = ()  # and its columns.
    pins: np.ndarray = None  # rows x columns: 1 where it is held to the body, 0 where it hangs.
    corner: np.ndarray = field(default=None)  # Where it begins on the picture, in metres.

    def size(self):
        return np.ptp(self.flat.reshape(-1, 2), axis=0)

    def faces(self):
        return quads(self.net)

    def places(self):
        """Where each point lies on the picture, in metres."""
        return self.flat + self.corner


def held(away, firm, free):
    """Pins of cloth that lies `away` metres from where it is sewn on: 1 up to `firm`, then
    less and less, and 0 from `free` on."""
    return 1 - soft((away - firm) / (free - firm))


def quads(net):
    """Four points each, turning left when seen from outside."""
    return np.stack([net[:-1, :-1], net[1:, :-1], net[1:, 1:], net[:-1, 1:]], axis=-1).reshape(-1, 4)


def packed(panels, across=2):
    """Puts the panels into rows of `across` and returns how much room they take."""
    below, widest = 0.0, 0.0
    for start in range(0, len(panels), across):
        row, left = panels[start:start + across], 0.0
        for panel in row:
            panel.corner = np.array([left, below]) + BORDER - panel.flat.reshape(-1, 2).min(axis=0)
            left += panel.size()[0] + 2 * BORDER
        below += max(panel.size()[1] for panel in row) + 2 * BORDER
        widest = max(widest, left)
    return widest, below
