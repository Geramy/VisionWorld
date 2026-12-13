"""Sews shirts: front, back and two sleeves lie flat around the body and are
drawn together at their seams."""
from dataclasses import replace

import numpy as np

from .draping import Skin, drape
from .measures import measured
from .nets import mirrored
from .panels import Panel, held
from .shirt_cut import STEP, cut_half, cut_sleeve
from .weave import Weave


# A shirt lies on the shoulders so far down from the neck, and hangs freely from there on.
HANGS = 0.08, 0.26
WAVES, FOLDS = 0.05, 10  # The skirt of a dress begins with so many small waves.
UNEVEN = 0.002  # Metres. Nobody wears a shirt exactly straight.


def sewn_shirt(form, cut, cloth):
    size = measured(form, cut.neck_width)
    front, back = cut_half(size, cut, cut.neck_drop), cut_half(size, cut, cut.neck_drop_back)
    table = [mirrored(front.net), mirrored(back.net)]
    hole = front.net[:front.pit + 1, -1]
    sleeve = cut_sleeve(size, cut, hole) if cut.sleeve else None
    ahead, behind = size.front + 0.03, size.back - 0.03
    places = [np.dstack([net, np.full(net.shape[:2], deep)]) for net, deep in zip(table, (ahead, behind))]
    if cut.flare is not None:
        places = [around(size, net, side) for net, side in zip(places, (1, -1))]
    if sleeve is not None:
        places += [worn_sleeve(size, sleeve, side, ahead - 0.03, behind + 0.04) for side in (1, -1)]
        table += [sleeve, sleeve]
    numbers, first = [], 0
    for net in places:
        numbers.append(first + np.arange(net.shape[0] * net.shape[1]).reshape(net.shape[:2]))
        first += numbers[-1].size
    weave = Weave(cloth.larger)
    for number, (net, flat) in enumerate(zip(numbers, table)):
        tight = np.ones(net.shape)
        if number < 2:
            half = front if number == 0 else back
            middle = net.shape[1] // 2
            tight[:3, middle - half.shoulder:middle + half.shoulder + 1] = cut.rib
        weave.add_net(net, flat, tighter=tight)
    free = round(cut.vent / STEP)  # Rows that are open at the sides.
    seams = seams_of(numbers, front, back, sleeve is not None, free)
    start = np.concatenate([net.reshape(-1, 3) for net in places])
    worn = form.rounded(size.pit[1])
    trunk, whole = worn.near(start), worn.near(start, with_arms=True)
    on_trunk = np.arange(len(start)) < numbers[0].size + numbers[1].size
    closed = drape(start, weave, Skin([trunk, whole], [on_trunk, ~on_trunk]), soft(cloth, 1.1), sewn=seams)
    now, points = welded(closed, seams)
    points += np.random.default_rng(8).normal(size=points.shape) * UNEVEN
    points = drape(points, weave, Skin([whole], [np.ones(len(points), bool)]), cloth, now=now,
                   limits=None if cut.tucked is None else tucked_in(form, whole, cut))
    return points, panels_of([now[net] for net in numbers], table, front, back,
                             None if cut.tucked is None else level_of(form, cut), free)


def around(size, net, side):
    """Puts the skirt of a dress around the legs like a cone, so that its width falls into folds
    on all sides. Flat in front and behind, all of it would hang at the hips."""
    share = np.clip((size.waist_height + 0.06 - net[..., 1]) / 0.08, 0, 1)
    wide = np.maximum(np.abs(net[:, -1:, 0]), 1e-6)  # A quarter of the way around.
    angle = net[..., 0] / wide * np.pi / 2
    radius = wide * 2 / np.pi * (1 + WAVES * np.sin(FOLDS * angle))
    cone = np.stack([radius * np.sin(angle), net[..., 1],
                     (size.front + size.back) / 2 + side * radius * np.cos(angle)], axis=-1)
    return net + (cone - net) * share[..., None]


def soft(cloth, seconds):
    return replace(cloth, seconds=seconds, slide=0.9)


def worn_sleeve(size, sleeve, side, ahead, behind):
    """Around the arm: the front half before it, the back half behind it."""
    joint = (size.pit + size.tip) / 2
    way = size.elbow - joint
    way = np.array([way[0], way[1], 0]) / np.hypot(way[0], way[1])
    up = np.array([-way[1], way[0], 0])
    half = sleeve.shape[1] // 2
    high = np.abs(sleeve[..., 1])
    top = np.linalg.norm(size.tip - size.pit) / 2 + 0.012
    start = joint - way * 0.01
    middle, deep = (size.tip[2] + size.pit[2]) / 2, 0.075
    flat = np.clip(high / 0.06, 0, 1)  # 0 on top of the arm, where the two halves meet.
    z = middle + np.sign(half - np.arange(sleeve.shape[1])) * deep * np.sqrt(flat * (2 - flat))
    places = start + sleeve[..., :1] * way + (top - high[..., None]) * up
    places[..., 2] = z
    return places * [side, 1, 1]


def seams_of(numbers, front, back, with_sleeves, free=0):
    """Pairs of points that are sewn together."""
    ahead, behind = numbers[:2]
    middle = ahead.shape[1] // 2
    found = []
    for side in (1, -1):
        edge = -1 if side == 1 else 0
        found.append((ahead[front.pit:len(ahead) - free, edge], behind[back.pit:len(behind) - free, edge]))
        columns = np.arange(front.shoulder, middle + 1)
        found.append((ahead[0, middle + side * columns], behind[0, middle + side * columns]))
        if with_sleeves:
            cap = numbers[2 if side == 1 else 3]
            half = cap.shape[1] // 2
            found.append((cap[0, :half + 1][::-1], ahead[:front.pit + 1, edge]))
            found.append((cap[0, half:], behind[:back.pit + 1, edge]))
            found.append((cap[:, 0], cap[:, -1]))
    return np.vstack([np.stack(pair, axis=1) for pair in found])


def welded(points, seams):
    """One point for all that were sewn together: new numbers, and the places."""
    group = np.arange(len(points))
    for _ in range(6):
        low = np.minimum(group[seams[:, 0]], group[seams[:, 1]])
        for side in (0, 1):
            np.minimum.at(group, seams[:, side], low)
        group = group[group]
    used, now = np.unique(group, return_inverse=True)
    places = np.zeros((len(used), 3))
    np.add.at(places, now, points)
    return now, places / np.bincount(now)[:, None]


def level_of(form, cut):
    """How high the waistband is that holds the shirt."""
    middle = (np.abs(form.points[:, 0]) < 0.006) & ~form.is_arm & (form.points[:, 1] > -0.2)
    return form.points[middle, 1].min() + cut.tucked


def tucked_in(form, tree, cut):
    """Draws what is under the waistband to the skin, softly."""
    level = level_of(form, cut)

    def limit(places):
        low = np.nonzero(places[:, 1] < level + 0.02)[0]
        share = np.clip((level + 0.02 - places[low, 1]) / 0.04, 0, 1) * 0.15
        for point, much in zip(low.tolist(), share):
            near, out, _, away = tree.find_nearest(places[point].tolist())
            if away > 0.004:
                places[point] += (np.array(near) + np.array(out) * 0.004 - places[point]) * much

    return limit


def panels_of(numbers, table, front, back, level, free=0):
    found = []
    for name, net, flat, half in (("front", numbers[0], table[0], front), ("back", numbers[1], table[1], back)):
        middle = net.shape[1] // 2
        low, high = middle - half.shoulder, middle + half.shoulder
        if name == "back":  # Seen from behind, the left of the body is on the left.
            net, flat = net[:, ::-1], flat[:, ::-1] * [-1, 1]
        lines = {"neck": flat[0, low:high + 1], "hem": flat[-1]}
        for side, edge, part in (("a", 0, flat[0, :low + 1]), ("b", -1, flat[0, high:])):
            lines |= {f"shoulder_{side}": part, f"hole_{side}": flat[:half.pit + 1, edge],
                      f"side_{side}": flat[half.pit:, edge]}
            if free:
                lines[f"vent_{side}"] = flat[-free - 1:, edge]
        columns = (*range(low, middle, 2), middle, *range(high, middle, -2))
        pins = held(flat[0, low, 1] - flat[..., 1], *HANGS)
        if level is not None:
            pins = np.maximum(pins, held(flat[..., 1] - level, 0, 0.04))
        found.append(Panel(name, net, flat, lines, rows=(half.pit, len(net) - 1 - free), columns=columns, pins=pins))
    for net, sleeve, is_left in zip(numbers[2:], table[2:], (True, False)):
        # Seen from outside with the cuff below, the front of the left sleeve is on the left.
        flat = np.stack([-sleeve[..., 1], -sleeve[..., 0]], axis=-1)
        if not is_left:
            net, flat = net[:, ::-1], flat[:, ::-1] * [-1, 1]
        found.append(Panel("sleeve", net, flat, {
            "cap": flat[0], "hem": flat[-1], "under_a": flat[:, 0], "under_b": flat[:, -1]}, is_left,
            columns=(net.shape[1] // 2,), pins=held(flat[:, net.shape[1] // 2, 1].max() - flat[..., 1], 0.04, 0.16)))
    return found
