"""Swimwear: cloth that lies on the body everywhere. It is not dropped but wrapped around, by
looking inwards at the body from all sides."""
from dataclasses import dataclass

import numpy as np

from .collar import outside
from .flat import laid_flat
from .nets import count_for
from .panels import Panel, quads
from .sewing import soft
from .trunk import BELLY, Trunk

STEP = 0.009
ACROSS = 41  # Points from one seam at the side to the other.
OFF = 0.0018  # So far over the skin it lies.
TURNS = 14  # Rows that go under the body between the legs.


@dataclass
class Wrap:
    """Heights are (degrees from the middle, metres) and count from the arm pits for what is on
    the chest, from the crotch for the rest. The front looks to 0 degrees, the side to 90."""
    front: tuple  # The upper edge in front
    back: tuple  # and behind.
    low: tuple = None  # The lower edge. Without it the cloth goes on between the legs,
    leg: float = 0.13  # and leaves the side at this height over the crotch.
    from_crotch: bool = False  # Whether the upper edge counts from there.
    narrow: float = 25.0  # Half as wide between the legs, in degrees.
    strap: tuple = None  # Where straps begin in front and behind, in degrees,
    wide: float = 0.014  # and how wide they are.


def edge(line, angles, start):
    """Heights of a soft line through the (degrees, metres) of one half."""
    at, high = np.array(line, float).T
    angles = np.abs(angles)
    number = np.clip(np.searchsorted(at, angles, side="right") - 1, 0, len(at) - 2)
    share = soft((angles - at[number]) / (at[number + 1] - at[number]))
    return start + high[number] + (high[number + 1] - high[number]) * share


def half(body, wrap, line, behind):
    """The rows of the front or the back, from the upper edge down."""
    side = np.linspace(-90, 90, ACROSS)
    top = edge(line, side, body.crotch if wrap.from_crotch else body.pit)
    if wrap.low is not None:
        low = edge(wrap.low, side, body.pit)
    else:
        low = np.full(ACROSS, body.crotch + wrap.leg)
    turned = (lambda angles: 180 - angles) if behind else (lambda angles: angles)
    count = count_for([[0, top[0]], [0, low[0]]], STEP)
    count = max(count, int(np.abs(top - low).max() / STEP / 1.5))
    rows = [body.ring(top + (low - top) * share, turned(side)) for share in np.linspace(0, 1, count)]
    if wrap.low is not None:
        return np.array(rows)
    # Down to where the body turns under, and then around it. The legs stay free.
    down = np.arange(body.crotch + wrap.leg - STEP, body.crotch + BELLY, -STEP)
    steps = len(down) + TURNS
    share = np.arange(1, steps + 1) / steps
    open_wide = 90 - (90 - wrap.narrow) * (soft(share * 0.94 + 0.06) if behind else share ** 0.55)
    for high, wide in zip(down, open_wide):
        angles = np.linspace(-wide, wide, ACROSS)
        rows.append(body.ring(np.full(ACROSS, high), turned(angles), body.left))
    for turn, wide in zip(np.linspace(0, 90, TURNS + 1)[1:], open_wide[len(down):]):
        angles = np.linspace(-wide, wide, ACROSS)
        rows.append(body.under(180 - turn if behind else turn, angles))
    return np.array(rows)


def drawn_tight(net, body, times=70):
    """Cloth goes straight over small hollows."""
    net = net.copy()
    for _ in range(times):
        soft_net = net.copy()
        soft_net[1:-1] += (net[:-2] + net[2:] - 2 * net[1:-1]) * 0.22
        soft_net[:, 1:-1] += (net[:, :-2] + net[:, 2:] - 2 * net[:, 1:-1]) * 0.22
        net = outside(soft_net.reshape(-1, 3), body.skin, OFF).reshape(net.shape)
    return outside(net.reshape(-1, 3), body.tree, OFF * 1.4).reshape(net.shape)


def strap(body, front, back, wide):
    """Over the shoulder, from a place in front to one behind."""
    middle = (front + back) / 2
    start, end = (np.arctan2(*(place - middle)[[1, 2]]) for place in (front, back))
    end += 2 * np.pi * (end < start)  # Over the shoulder, and not below.
    rows = []
    for share in np.linspace(0, 1, 26):
        angle = start + (end - start) * share
        way = np.array([0, np.sin(angle), np.cos(angle)])
        x = front[0] + (back[0] - front[0]) * share
        rows.append([body.left(np.array([x + off, *middle[1:]]), way) for off in np.linspace(-wide, wide, 5) / 2])
    net = np.array(rows)
    for _ in range(6):
        net[1:-1] += (net[:-2] + net[2:] - 2 * net[1:-1]) * 0.25
        net = outside(net.reshape(-1, 3), body.form.whole, OFF * 1.5).reshape(net.shape)
    return net


def sewn_swimwear(form, wraps, cloth):
    """`wraps` has one Wrap for each part, such as the top and the bottom of a bikini."""
    body, points, panels, first = Trunk(form), [], [], 0

    def numbered(net):
        nonlocal first
        points.append(net.reshape(-1, 3))
        first += net[..., 0].size
        return first - net[..., 0].size + np.arange(net[..., 0].size).reshape(net.shape[:2])

    for wrap in wraps:
        front, back = half(body, wrap, wrap.front, False), half(body, wrap, wrap.back, True)
        rows = len(front) if wrap.low is not None else len(front) + len(back) - 1
        if wrap.low is None:  # One piece of cloth, from the front under the body to the back.
            whole = drawn_tight(np.concatenate([front, back[-2::-1]]), body)
            front, back = whole[:len(front)], whole[len(front) - 1:][::-1]
        else:
            front, back = drawn_tight(front, body), drawn_tight(back, body)
        seam = min(len(front), len(back)) if rows == len(front) else upper_rows(front, back)
        ahead, behind = numbered(front), numbered(back)
        behind[:seam, [0, -1]] = ahead[:seam, [0, -1]]
        if wrap.low is None:
            behind[-1] = ahead[-1]
        panels += [panel_of("front", ahead, np.vstack(points), seam),
                   panel_of("back", behind[:, ::-1], np.vstack(points), seam)]
        if wrap.strap is not None:
            for side, is_left in ((1, True), (-1, False)):
                ends = [net[1, int(round((side * at / 90 + 1) / 2 * (ACROSS - 1)))]
                        for net, at in zip((front, back), wrap.strap)]
                net = strap(body, *ends, wrap.wide)
                panels.append(strap_panel(numbered(net), net, is_left))
    return np.vstack(points), panels


def upper_rows(front, back):
    """How many rows front and back have in common at the side, from above."""
    count = 0
    while np.linalg.norm(front[count, 0] - back[count, 0]) < 0.02:
        count += 1
    return count


def panel_of(name, net, points, seam):
    used, numbers = np.unique(net, return_inverse=True)
    numbers = numbers.reshape(net.shape)
    middle = net.shape[1] // 2
    flat = laid_flat(points, quads(net), (net[0, middle], net[-1, middle]))[net]
    if flat[0, -1, 0] < flat[0, 0, 0]:
        flat = flat * [-1, 1]
    lines = {"top": flat[0], "low": flat[-1], "side_a": flat[:seam, 0], "side_b": flat[:seam, -1],
             "leg_a": flat[seam - 1:, 0], "leg_b": flat[seam - 1:, -1]}
    return Panel(name, net, flat, lines, rows=(seam - 1,), columns=(middle,), pins=np.ones(net.shape))


def strap_panel(numbers, net, is_left):
    along = np.concatenate([[0], np.cumsum(np.linalg.norm(np.diff(net[:, 2], axis=0), axis=1))])
    across = np.linalg.norm(net[:, -1] - net[:, 0], axis=1).mean() * np.linspace(0, 1, net.shape[1])
    flat = np.stack(np.meshgrid(across, -along), axis=-1)
    return Panel("strap", numbers[::-1], flat[::-1], {"edge_a": flat[:, 0], "edge_b": flat[:, -1]}, is_left,
                 columns=(2,), pins=np.ones(numbers.shape))
