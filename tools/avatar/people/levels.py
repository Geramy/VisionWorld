"""The simpler versions of a person that are drawn further away. Runs inside Blender."""
import numpy as np

from .assets import Material
from .covering import cover, legs_of
from .creases import creased
from .layering import largest
from .lining import with_linings
from .parts import Part
from .rims import TUCKED, edges_of
from .thinning import area, count, shared_out, thin

# Inside the mouth and the eyes nobody looks closely, even from near by.
NEAR_AT_MOST = {"Eyes": 1100, "Tongue": 240}
WORTH = {"middle": {"Head": 2.6, "Body": 1.1, "Eyes": 0.25, "Teeth": 0.12, "Brows": 0.5, "Beard": 0.5, "Hair": 1.7},
         "halfway": {"Head": 3.2, "Body": 1.0, "Eyes": 0.35, "Teeth": 0.12, "Brows": 0.2, "Beard": 0.5, "Hair": 2.2},
         "far": {"Head": 1.8, "Body": 1.0, "Eyes": 0.1, "Brows": 0.06, "Beard": 0.3},
         "remote": {"Head": 1.5, "Body": 0.9, "Eyes": 0.1, "Beard": 0.3, "Hair": 2.4, "Hat": 1.4},
         "horizon": {"Head": 0.8, "Body": 0.8}}
# What lies flat in a skirt at rest bends at the knees.
SKIRT_WORTH = {"middle": 3.0, "far": 2.5, "horizon": 2.0}
# Square metres of cloth that are worth as much as hair, and the least and most for a piece.
USUAL_CLOTH, LEAST_WORTH, MOST_WORTH = 0.5, 0.65, 3.0
BARE_WORTH = 1.6  # Of the body, as skirts are often worn with bare arms and legs.
LOOSE = ("Clothes", "Hair", "Hat", "Glasses", "Sandals")  # What needs fewer triangles when there is more of it.
HEM = 0.15  # Metres above the lowest point of a skirt that can belong to its hem.
COARSE = ("far", "horizon")
TRIES = 8
# Where cloth has few points, a lining of many comes through it as soon as arms move.
LINING_RINGS = {"middle": 3, "halfway": 1, "far": 1}
BENDS = 0.03  # Cloth folds in the wrong places where it bends if few points are left there.
LEAST = {("far", "Sandals"): 56}  # Or the soles break into splinters.
# How far over the skin cloth covers it, how deep the skin goes, and how far it goes on: that of
# the legs further, as one looks into short pants when they run.
UNDER = {"middle": (0.06, 0.012, 0.05, 0.1), "far": (0.12, 0.02, 0.02, 0.2), "horizon": (0.12, 0.015, 0.0, 0.0)}
SKIN_BELOW = 0.02  # Skin ends this far above the hem of a shirt that hangs over shorts.
CLOTH_BELOW = 0.006  # Cloth under cloth goes this much deeper, as each piece moves on its own.
# Pixels of each part in a picture of 1024, and where they lie.
TILES = {"Head": (0, 0, 512), "Body": (512, 0, 512), "Clothes0": (0, 512, 512), "Clothes1": (512, 512, 256),
         "Clothes2": (768, 512, 256), "Sandals": (768, 512, 256), "Hair": (512, 768, 256), "Hat": (512, 768, 256),
         "Beard": (768, 768, 128), "Teeth": (896, 768, 64), "Glasses": (896, 832, 64), "Eyes": (768, 896, 128),
         "Brows": (896, 896, 128)}


def seam_of(parts, ring):
    """Where head and body meet."""
    head = next(part for part in parts if part.name == "Head")
    return head.points[np.isin(head.numbers, ring)]


def within(wanted, made, rings=3):
    """What `made` returns for a number of triangles, with linings that count among them."""
    def finished(parts):
        return with_linings(parts, rings) if rings else parts

    plain = made(wanted)
    extra = sum(map(count, finished(plain))) - sum(map(count, plain))
    for _ in range(TRIES):
        parts = finished(made(wanted - extra))
        over = sum(map(count, parts)) - wanted
        if over <= 0:
            break
        # Other edges remain each time, with other linings, and some hair cannot get simpler.
        extra += over
    return with_creases(parts)


def with_creases(parts):
    return [creased(part) if part.name.startswith(("Clothes", "Hat")) else part for part in parts]


def near(parts, wanted, ring):
    return within(wanted, lambda most: thinner(parts, most, ring))


def thinner(parts, wanted, ring):
    seam = seam_of(parts, ring)
    parts = [thin(part, NEAR_AT_MOST.get(part.name, count(part))) for part in parts]
    free = [part for part in parts if part.name == "Body" or part.name.startswith(LOOSE)]
    allowed = shared_out(free, wanted - sum(count(part) for part in parts if part not in free), {"Body": 2})
    return [thin(part, allowed[part.name], seam if part.name == "Body" else ()) if part in free else part
            for part in parts]


def lowest(part):
    return part.points[:, 1].min()


def deeper(parts, over, below, margin, leg_margin, ring, legs, skirts, hem):
    """Moves and cuts what lies under clothes."""
    done, outer = [], []
    for part in sorted(parts, key=lambda part: not part.name.startswith("Clothes")):
        if part.name == "Body" or part.name.startswith("Clothes"):
            if part.name == "Body":
                for number, shirt in enumerate(outer):
                    if any(lowest(other) < lowest(shirt) for other in outer[number + 1:]):
                        part = cover(part, [shirt], over, below=below, margin=SKIN_BELOW, kept=ring)
                far = np.where(part.weights[:, legs].sum(axis=1) > 0.5, leg_margin, margin)
                part = cover(part, outer, over, below=below, margin=far, kept=ring, hem=hem,
                             legs=legs if skirts else ())
            else:
                part = cover(part, outer, over, below=below + CLOTH_BELOW, margin=TUCKED if margin else 0)
        done.append(part)
        if part.name.startswith("Clothes"):
            outer.append(part)
    return sorted(done, key=lambda part: [other.name for other in parts].index(part.name))


def by_size(parts):
    """What clothes are worth: the corners of a whole suit show sooner than those of a shoe."""
    return {part.name: float(np.clip(area(part) / USUAL_CLOTH, LEAST_WORTH, MOST_WORTH))
            for part in parts if part.name.startswith(("Clothes", "Hat", "Glasses", "Sandals"))}


def further(parts, level, definition, pictures, ring):
    """One mesh with one picture. Levels that are `like` the same one get the same picture."""
    like = level["like"]
    is_plain = like in COARSE or level["name"] != like
    worth = WORTH.get(level["name"], WORTH[like])
    used = [part for part in parts
            if part.name in worth or part.name.startswith(LOOSE)]
    if like in COARSE:  # Of sandals only the soles can be seen.
        used = [largest(part, 2) if part.name == "Sandals" else part for part in used]
    # Few triangles lie loosely on each other, so each layer goes deeper under the next.
    skirts = [part.name for part in used if part.weights[:, len(definition.bones):].any()]
    hem = min((part.points[:, 1].min() for part in used if part.name in skirts), default=0.0)
    used = deeper(used, *UNDER[like], ring, legs_of(definition.bones), skirts, hem)
    worth = {**worth, **by_size(used)}
    if skirts:
        worth = {**worth, "Body": max(worth["Body"], BARE_WORTH), **dict.fromkeys(skirts, SKIRT_WORTH[like])}
    # Further away the arms need the triangles more than an exact seam at the neck.
    seam = () if like in COARSE else seam_of(parts, ring)

    kept = {"Head": seam, "Body": seam}
    if like == "middle":
        # Without its points a hem would lose the folds that hang between the legs.
        kept |= {part.name: hem_of(part) for part in used if part.name in skirts}

    def made(most):
        allowed = shared_out(used, most, worth)
        for name in allowed:
            allowed[name] = max(allowed[name], LEAST.get((like, name), 12))
        return [thin(part, allowed[part.name], kept.get(part.name, ()),
                     BENDS if is_plain and part.name.startswith("Clothes") else 0)
                for part in used]

    size = level["texture"]
    wanted = level["triangles"] * 0.97
    thinned = within(wanted, made, LINING_RINGS.get(level["name"], 0))
    look = np.zeros((1024, 1024, 4), np.float32)
    for part in used:
        paint_tile(look, part, pictures.get(part.name))
    merged = merge(thinned, "Person" + level["suffix"], used, level["shapeNames"])
    names = [part.name for part in parts]
    merged.pieces = np.concatenate([np.full(len(part.points), names.index(part.name) + 1)
                                    for part in thinned])
    merged.weights = onto(merged.weights, definition, level["boneNames"])
    if size:
        merged.colors = np.vstack([np.ones_like(part.points) if part.colors is None else part.colors
                                   for part in thinned])
    else:
        merged.colors = colors_at(look, merged)
        head = next(part for part in thinned if part.name == "Head")
        start = sum(len(part.points) for part in thinned[:thinned.index(head)])
        mine = slice(start, start + len(head.points))
        merged.colors[mine] = merged.colors[mine] * 0.25 + np.median(merged.colors[mine], axis=0) * 0.75
    return merged, smaller(look, size) if size else None


def hem_of(skirt):
    points = skirt.points[sorted({end[0] for edge in edges_of(skirt)[0] for end in edge[:2]})]
    return points[points[:, 1] < points[:, 1].min() + HEM]


def edges(part):
    uvs = np.array([part.uvs[uv] for face in part.faces for _, uv in face])
    return uvs.min(axis=0), np.maximum(uvs.max(axis=0) - uvs.min(axis=0), 1e-6)


def paint_tile(look, part, picture):
    left, bottom, size = TILES[part.name]
    low, span = edges(part)
    steps = 3
    at = (np.arange(size * steps) + 0.5) / (size * steps)
    at = (at * size - 2) / (size - 4)  # Two pixels around the edge, against bleeding.
    if picture is None:
        look[bottom:bottom + size, left:left + size] = (*part.material.color, 1)
        return
    high, wide = picture.shape[:2]
    columns = np.floor((low[0] + at * span[0]) * wide).astype(int) % wide
    rows = np.floor((low[1] + at * span[1]) * high).astype(int) % high
    tile = picture[rows][:, columns].reshape(size, steps, size, steps, 4)
    solid = tile[..., 3:]
    color = (tile[..., :3] * solid).sum(axis=(1, 3)) / np.maximum(solid.sum(axis=(1, 3)), 1e-4)
    alpha = solid.mean(axis=(1, 3)) if part.material.see_through else np.ones((size, size, 1), np.float32)
    usual = (tile[..., :3] * solid).sum(axis=(0, 1, 2, 3)) / max(solid.sum(), 1e-4)
    color = np.where(solid.sum(axis=(1, 3)) > 0.01, color, usual)
    look[bottom:bottom + size, left:left + size] = np.concatenate([color, alpha], axis=2)


def merge(parts, name, full, shapes):
    points, normals, faces, uvs, weights, first, first_uv = [], [], [], [], [], 0, 0
    moved = {shape: [] for shape in shapes}
    slid = {slide: [] for part in parts for slide in part.slides}
    for part, whole in zip(parts, full):
        left, bottom, size = TILES[part.name]
        low, span = edges(whole)
        uvs.append((np.array([left, bottom]) + 2 + (part.uvs - low) / span * (size - 4)) / 1024)
        faces += [[(point + first, uv + first_uv) for point, uv in face] for face in part.faces]
        points.append(part.points)
        normals.append(part.normals)
        weights.append(part.weights)
        for shape in shapes:
            moved[shape].append(part.shapes.get(shape, np.zeros_like(part.points)))
        for slide in slid:
            slid[slide].append(part.slides.get(slide, np.zeros_like(part.points)))
        first, first_uv = first + len(part.points), first_uv + len(part.uvs)
    return Part(name, np.vstack(points), np.vstack(normals), faces, np.vstack(uvs), np.vstack(weights),
                Material(see_through=True), 
                *({name: np.vstack(offsets) for name, offsets in moves.items()} for moves in (moved, slid)))


def onto(weights, definition, bones):
    """Gives the share of every other bone to the next bone above it that is used."""
    names = list(definition.bones)
    kept = weights.copy()
    kept[:, :len(names)] = 0  # The helpers are used at every distance.
    for column, name in enumerate(names):
        target = next(bone for bone in [name, *definition.ancestors(name)] if bone in bones)
        kept[:, names.index(target)] += weights[:, column]
    return kept


def smaller(look, size):
    step = 1024 // size
    return look.reshape(size, step, size, step, 4).mean(axis=(1, 3))


def colors_at(look, part):
    """The usual color around each point."""
    soft = smaller(look, 64)
    sums, counts = np.zeros((len(part.points), 3)), np.zeros((len(part.points), 1))
    for face in part.faces:
        middle = np.mean([part.uvs[uv] for _, uv in face], axis=0)
        for point, uv in face:
            u, v = np.clip((part.uvs[uv] * 0.6 + middle * 0.4) * 64, 0, 63).astype(int)
            sums[point] += soft[v, u, :3]
            counts[point] += 1
    return sums / np.maximum(counts, 1)

