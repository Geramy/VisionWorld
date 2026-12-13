"""The threads of a garment: which points hold each other, and at which distance."""
import numpy as np

# How far apart the points of a pair are in a net, in rows and columns.
STRAIGHT = ((0, 1), (1, 0))
SLANTING = ((1, 1), (1, -1))
BENDING = ((2, 0), (0, 2))
FOLDING = ((4, 0), (0, 4))


class Weave:
    """Lists of pairs of points with their lengths. `larger` cloth than its form makes folds."""

    def __init__(self, larger=0.0):
        self.larger = larger
        self.lists = {kind: [] for kind in (STRAIGHT, SLANTING, BENDING, FOLDING)}

    def add_net(self, numbers, places, closed_from=None, tighter=None):
        """`numbers` are the points of a net in rows and columns, and `places` where each lies,
        flat or on the body. From the row `closed_from` on its columns go all the way around.
        `tighter` has for each crossing how much of its length a thread keeps."""
        for kind, found in self.lists.items():
            for down, across in kind:
                found.append(pairs_in(numbers, places, down, across, self.larger, tighter))
                if closed_from is not None and across > 0 and not down:
                    tube = numbers[closed_from:, :-1], places[closed_from:, :-1]
                    ends = [np.concatenate([rows[:, -across:], rows[:, :across]], axis=1) for rows in tube]
                    found.append(pairs_in(*ends, 0, across, self.larger))

    def pairs(self, kind, now=None):
        """All pairs of a kind and their lengths. `now` has new numbers for points that were
        sewn together."""
        pairs, lengths = (np.concatenate(rows) for rows in zip(*self.lists[kind]))
        if now is not None:
            pairs = now[pairs]
        pairs = np.sort(pairs, axis=1)
        _, first = np.unique(pairs, axis=0, return_index=True)
        keep = first[pairs[first, 0] != pairs[first, 1]]
        return pairs[keep], lengths[keep]


def pairs_in(numbers, places, down, across, larger, tighter=None):
    rows, columns = numbers.shape
    first = slice(0, rows - down), slice(max(0, -across), columns - max(0, across))
    second = slice(down, rows), slice(max(0, across), columns + min(0, across))
    lengths = np.linalg.norm(places[first] - places[second], axis=-1) * (1 + larger)
    if tighter is not None:
        lengths = lengths * (tighter[first] + tighter[second]) / 2
    return np.stack([numbers[first], numbers[second]], axis=-1).reshape(-1, 2), lengths.ravel()


def grouped(pairs):
    """Numbers of pairs, so that within a group each point is used once."""
    used, color = {}, np.empty(len(pairs), int)
    for number, (a, b) in enumerate(pairs.tolist()):
        taken = used.setdefault(a, 0) | used.setdefault(b, 0)
        free = (~taken & (taken + 1)).bit_length() - 1
        color[number] = free
        used[a] |= 1 << free
        used[b] |= 1 << free
    return [np.nonzero(color == number)[0] for number in range(color.max() + 1)]
