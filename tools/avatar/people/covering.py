"""Takes away the skin that clothes cover, and pulls in what would poke through them.
Runs inside Blender."""
from dataclasses import replace

import numpy as np
from mathutils.bvhtree import BVHTree

from .buried import without_buried
from .hairline import laid_down
from .layering import lifted, small_groups, without_hidden
from .parts import barycentric
from .rims import TUCKED, UNDER_CLOTH, away_from, moves_alike

# Clothes this close over the skin cover it, and skin this far outside them pokes through.
OVER, THROUGH = 0.045, 0.03
OVER_ARMS = 0.1  # Sleeves are wide and still hide the arm and the arm pit.
ARMS = "UpperArm", "Shoulder", "upperChest", "chest"
BELOW = 0.004
# A point is below cloth if the way to it is as straight as this cosine.
BESIDE = 0.8
# Skirts hang this far from the legs. Legs under them would come through at every step.
SKIRT = 0.35
# Hair further from the head than this hangs, and does not grow there.
CLOSE_HAIR = 0.014
# Hair this close to the head goes where the head goes, and hair twice as far does not.
BY_THE_HEAD = 0.04
# Skin goes on this far under the edge of clothes, in metres, for who looks into them from near.
MARGIN = 0.06
# In short pants one sees more of the thighs when they run.
THIGH_MARGIN = 0.2
# Shorts go on this far under a shirt that hangs over them, as it lifts when somebody sits.
UNDER_SHIRT = 0.1
# There it sinks by this much more, from so far behind the edge on to so far, so that it
# never comes through.
SINKS, SINKS_FROM, SINKS_TO = 0.010, 0.008, 0.035
TOUCHES = 0.01  # It may lie a little outside the skirt.
# Legs go on under a skirt, because it lifts at every step: over this share of the way from
# the hem to the hips, and so far under the cloth, in metres.
LEG_SHARE, LEG_BELOW = 0.75, 0.018
# A thicker leg sweeps further when it turns in a skirt, so this share of what the skirt
# gains stays free, from this far above the hem.
FREE_SHARE, FREE_ABOVE = 0.35, 0.06
TIPPED = 0.8  # The cosine of the most that cloth turns on a heavier or thinner body.
# Looking out from a point in this many directions, so few may miss the clothes before
# somebody could see it.
DIRECTIONS, SLIPS = 96, 0.04
# From an arm pit one looks down out of a wide shirt, but nobody looks up there.
ARM_PIT, ARM_PIT_SLIPS = 0.2, 0.2  # The share of the upper arm, and the directions.


def directions(count):
    """Spread evenly over a ball."""
    steps = np.arange(count) + 0.5
    up, around = 1 - 2 * steps / count, np.pi * (1 + 5 ** 0.5) * steps
    flat = np.sqrt(1 - up * up)
    return np.stack([flat * np.cos(around), up, flat * np.sin(around)], axis=1)


LOOKS = directions(DIRECTIONS)


def is_enclosed(tree, point, normal, slips=SLIPS):
    """Whether cloth is all around, however far from the skin."""
    ahead = LOOKS[LOOKS @ normal > 0.1]
    free = sum(tree.ray_cast(point + normal * 1e-3, look)[0] is None for look in ahead)
    return free <= slips * len(ahead)


def tree_of(parts):
    points, faces, first = [], [], 0
    for part in parts:
        points += part.points.tolist()
        faces += [[first + corner[0] for corner in face] for face in part.faces]
        first += len(part.points)
    return BVHTree.FromPolygons(points, faces) if faces else None


def neighbours_of(count, faces):
    """Pairs of points that share an edge."""
    pairs = {(face[i][0], face[(i + 1) % len(face)][0]) for face in faces for i in range(len(face))}
    return np.array([pair for a, b in pairs for pair in ((a, b), (b, a))])


def cover(skin, clothes, over=OVER, legs=(), below=BELOW, margin=MARGIN, kept=(), hem=0.0, slips=SLIPS):
    """Returns the skin without its covered faces."""
    tree = tree_of(clothes)
    if not tree:
        return skin
    covered, room = np.zeros(len(skin.points), bool), np.full(len(skin.points), np.inf)
    over, slips = (np.broadcast_to(value, len(skin.points)) for value in (over, slips))
    wide = skin.weights[:, legs].sum(axis=1) > 0.5 if len(legs) else np.zeros(len(skin.points), bool)
    for index, (point, normal) in enumerate(zip(skin.points, skin.normals)):
        _, _, _, away = tree.ray_cast(point + normal * 1e-4, normal, SKIRT if wide[index] else over[index])
        _, cloth_normal, _, inside = tree.ray_cast(point, -normal, THROUGH)
        if inside is not None and cloth_normal.dot(normal.tolist()) > 0.3 and (away is None or inside < away):
            covered[index], room[index] = True, -inside
        elif away is not None:
            covered[index], room[index] = True, away
        elif is_enclosed(tree, point, normal, slips[index]):
            covered[index] = True
    if skin.name == "Body":
        # In the navel and other folds a few points look past the cloth.
        corners = [[corner for corner, _ in face] for face in skin.faces]
        for index in small_groups(np.nonzero(~covered)[0].tolist(), corners):
            place, _, _, away = tree.find_nearest(skin.points[index])
            if away < over[index]:
                covered[index], room[index] = True, (np.array(place) - skin.points[index]) @ skin.normals[index]
    if skin.numbers is not None and len(kept):
        # The ring at the neck must meet the head.
        ring = np.isin(skin.numbers, kept)
        covered[ring], room[ring] = False, np.inf
    behind = away_from(skin.points, skin.points[~covered])
    sunk = below + SINKS * np.clip((behind - SINKS_FROM) / (SINKS_TO - SINKS_FROM), 0, 1)
    depth = np.maximum(np.where(wide, LEG_BELOW, sunk) - room, 0)
    gone = covered & (behind > margin)
    if wide.any():
        gone &= ~wide | (skin.points[:, 1] > hem + LEG_SHARE * (skin.points[wide, 1].max() - hem))
    faces = [face for face in skin.faces if not all(gone[point] for point, _ in face)]
    skin = replace(skin, points=skin.points - skin.normals * depth[:, None], faces=faces)
    return replace(skin, slides=taken_along(skin, clothes, tree, set(kept), wide=wide, hem=hem)).without_unused()


def taken_along(skin, clothes, tree, free=(), over=OVER, wide=None, hem=0.0):
    """The slides of `skin`, but what is right below cloth keeps its distance to it, so that
    it never comes through. `tree` has the faces of all `clothes`, and points with the
    numbers in `free` stay as they are. The `wide` ones hang free in a skirt. They move on
    their own, but never closer to it, as several sliders may add up."""
    faces = [(part, face) for part in clothes for face in part.faces]
    slides = {slide: offsets.copy() for slide, offsets in skin.slides.items()}
    for index, point in enumerate(skin.points):
        hangs = wide is not None and wide[index]
        place, number, away = nearest_over(tree, faces, point, over, None if hangs else skin.weights[index])
        if away > (SKIRT if hangs else over) or (skin.numbers is not None and skin.numbers[index] in free):
            continue
        part, face = faces[number]
        corners, shares = shares_in(np.array(place), [corner for corner, _ in face], part.points)
        above = normal_of(part.points[corners])
        deep = (point - place) @ above
        if deep > 0 or -deep < BESIDE * away:
            continue  # Outside, or beyond the edge of the cloth.
        for slide, offsets in slides.items():
            moved = part.slides[slide][corners]
            if hangs:
                gained = shares @ moved @ above
                room = FREE_SHARE * max(gained, 0) * np.clip((point[1] - hem) / FREE_ABOVE, 0, 1)
                offsets[index] -= above * max(offsets[index] @ above - gained + room, 0)
            else:
                offsets[index] = shares @ moved + (turned(above, part.points[corners] + moved) - above) * deep
    return slides


def nearest_over(tree, faces, point, reach, weights):
    """The nearest cloth, and which face it is. Between the legs the other one may be nearer,
    so it is better one that moves with the same bones as `weights`."""
    def is_alike(hit):
        part, face = faces[hit[2]]
        corners, shares = shares_in(np.array(hit[0]), [corner for corner, _ in face], part.points)
        return moves_alike(part, corners, shares, weights)

    first = tree.find_nearest(point)
    if weights is not None and first[3] < reach and not is_alike(first):
        around = sorted(tree.find_nearest_range(point, reach), key=lambda hit: hit[3])
        first = next(filter(is_alike, around), first)
    return first[0], first[2], first[3]


def beside_head(hair, head):
    """The slides of `hair`, but what hangs near the head moves with the skin there. Some
    hair hangs on points so far away that a narrow face would leave a gap."""
    away = np.linalg.norm(hair.points[:, None] - head.points, axis=2)
    nearest = away.min(axis=1, keepdims=True)
    shares = np.exp(-((away - nearest) / (BY_THE_HEAD / 2)) ** 2)
    shares /= shares.sum(axis=1, keepdims=True)
    close = np.clip(2 - nearest / BY_THE_HEAD, 0, 1)
    return {slide: offsets + (shares @ head.slides[slide] - offsets) * close
            for slide, offsets in hair.slides.items()}


def turned(above, corners):
    """The way out of the cloth when its `corners` have moved. A sliver may tip over, and what
    lies below does not swing around with it."""
    now = normal_of(corners)
    return now if now @ above > TIPPED else above


def normal_of(corners):
    normal = np.cross(corners[1] - corners[0], corners[2] - corners[0])
    return normal / max(np.linalg.norm(normal), 1e-12)


def shares_in(place, face, points):
    """The triangle of a face that a place lies in, and the share of each corner."""
    found = []
    for i in range(1, len(face) - 1):
        corners = [face[0], face[i], face[i + 1]]
        shares = np.maximum(barycentric(place, points[corners]), 0)
        found.append((shares.sum(), i, corners, shares / shares.sum()))
    return min(found)[2:]


def without_tucked(piece, skirt):
    """Takes away what is deep inside a skirt. The folds of a skirt open wide at every step."""
    tree = tree_of([skirt])
    around = ((1, 0, 0), (-1, 0, 0), (0, 0, 1), (0, 0, -1))
    inside = np.array([tree.find_nearest(point)[3] < TOUCHES or
                       all(tree.ray_cast(point, look)[0] is not None for look in around) for point in piece.points])
    away = away_from(piece.points, piece.points[~inside])
    faces = [face for face in piece.faces if not all(away[point] > TUCKED for point, _ in face)]
    return replace(piece, faces=faces).without_unused()


def legs_of(bones):
    """The numbers of the bones whose skin may lie under a skirt."""
    return [number for number, name in enumerate(bones) if name.endswith(("UpperLeg", "LowerLeg"))]


def mostly(part, bones, name, share=0.5):
    """Which points move with the bones that end in `name` by more than this share."""
    return part.weights[:, [number for number, bone in enumerate(bones) if bone.endswith(name)]].sum(axis=1) > share


def layer(parts, ring, bones, skirts=()):
    """Covers the skin with the clothes, and each piece with those named before it."""
    legs = legs_of(bones) if skirts else ()
    clothes = [part for part in parts if part.name.startswith("Clothes")]
    layers, outer = [], []
    body = next(part for part in parts if part.name == "Body")
    clothes = [lifted(piece, clothes[number + 1:], body) for number, piece in enumerate(clothes)]
    for piece in map(without_hidden, clothes):
        for skirt in (other for other in outer if other.name in skirts):
            piece = without_tucked(piece, skirt)
        if outer:
            piece = without_buried(piece, tree_of(outer))
        margin = np.where(mostly(piece, bones, "UpperLeg"), UNDER_SHIRT, TUCKED)
        outer.append(cover(piece, outer, below=UNDER_CLOTH, margin=margin))
    layers += outer
    hem = min((piece.points[:, 1].min() for piece in layers if piece.name in skirts), default=0.0)
    head = next(part for part in parts if part.name == "Head")
    hair = [laid_down(part, head) for part in parts if part.name == "Hair"]
    hair = [replace(part, slides=beside_head(part, head)) for part in hair]
    found = []
    for part in (part for part in parts if not part.name.startswith("Clothes")):
        if part.name == "Body":
            margin = np.where(mostly(part, bones, "UpperLeg"), THIGH_MARGIN, MARGIN)
            over = np.where(mostly(part, bones, ARMS), OVER_ARMS, OVER)
            part = cover(part, layers, over, legs, margin=margin, kept=ring, hem=hem,
                         slips=np.where(mostly(part, bones, "UpperArm", ARM_PIT), ARM_PIT_SLIPS, SLIPS))
        elif part.name == "Head" and hair:
            part = replace(part, slides=taken_along(part, hair, tree_of(hair), set(ring), CLOSE_HAIR))
        found.append(hair[0] if part.name == "Hair" else part)
    return found + layers


def hair_over(skin, hair, solid, cheeks):
    """How much hair lies close over each point of the skin, from 0 to 1, fading at the
    edge. Hair hangs over the `cheeks` but does not grow there. `solid` tells whether the
    picture of the hair is solid at a (u, v)."""
    triangles = [(face[0], face[i], face[i + 1]) for face in hair.faces for i in range(1, len(face) - 1)]
    tree = BVHTree.FromPolygons(hair.points.tolist(), [[corner[0] for corner in t] for t in triangles])

    def covered(point, normal):
        start, left = point, CLOSE_HAIR
        for _ in range(8):
            hit, _, index, away = tree.ray_cast(start + normal * 1e-4, normal, left)
            if hit is None:
                return False
            corners = triangles[index]
            shares = barycentric(np.array(hit), hair.points[[corner[0] for corner in corners]])
            if solid(shares @ hair.uvs[[corner[1] for corner in corners]]):
                return True
            start, left = np.array(hit), left - away - 1e-4
            if left <= 0:
                return False
        return False

    amount = np.array([covered(*pair) for pair in zip(skin.points, skin.normals)], float)
    amount[cheeks] = 0
    pairs = neighbours_of(len(skin.points), skin.faces)
    count = np.bincount(pairs[:, 0], minlength=len(amount))
    return (amount + np.bincount(pairs[:, 0], amount[pairs[:, 1]], len(amount)) / count) / 2
