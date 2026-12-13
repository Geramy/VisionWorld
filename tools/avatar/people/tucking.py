"""Lengthens what is tucked into other clothes but ends right below their edge, so that
they have something to close onto. Runs inside Blender."""
from collections import defaultdict
from dataclasses import replace

import numpy as np

from .lining import DEEP, Rings, flat_on, unit
from .rims import Below, edges_of

LONG = DEEP + 0.01  # So deep inside an edge needs no lining.
ABOVE = 0.003  # The new cloth lies so far off the skin, with which it moves.


def with_tail(piece, outer, skin):
    """`piece` with a strip of cloth along each edge that ends less than DEEP inside `outer`."""
    (edges, place), over, body, new = edges_of(piece), Below(outer), Below(skin), Rings(piece)
    rims = np.array([part.points[end] for part in outer for edge in edges_of(part)[0] for end, _ in edge[:2]])
    if not edges or not len(rims) or piece.colors is not None:
        return piece
    into, made = defaultdict(lambda: np.zeros(3)), {}
    for a, b, face in edges:
        start, along = piece.points[a[0]], unit(piece.points[b[0]] - piece.points[a[0]])
        inner = piece.points[[corner for corner, _ in face]].mean(axis=0) - start
        for end in (a[0], b[0]):
            into[place[end]] += unit(inner - along * (inner @ along))

    def lengthened(point):
        here, below = piece.points[point], body.under(piece.points[point], piece.weights[point])
        if below is None or not over.hides(here, below[3]):
            return None
        way, rim = flat_on(-into[place[point]], below[3]), rims[np.linalg.norm(rims - here, axis=1).argmin()]
        deep = (here - rim) @ way
        if not 0 <= deep < DEEP or np.linalg.norm(here - rim) > DEEP:
            return None
        end = body.under(here + way * (LONG - deep), piece.weights[point])
        if end is None:
            return None
        source, corners, shares, normal, hit = end
        return new.add(hit + normal * ABOVE, normal, source, corners, shares)

    for end in {end for edge in edges for end, _ in edge[:2]}:
        key = place[end]
        if key not in made:
            made[key] = lengthened(end)
    faces, uvs = [], []
    for a, b, _ in edges:
        far, near = made[place[b[0]]], made[place[a[0]]]
        if far is None or near is None:
            continue
        first = len(piece.uvs) + len(uvs)
        uvs += [piece.uvs[a[1]], piece.uvs[b[1]]]
        faces.append([b, a, (near, first), (far, first + 1)])
    if not faces:
        return piece
    names = {kind: sorted(set(getattr(piece, kind)).union(*(getattr(part, kind) for part in skin)))
             for kind in ("shapes", "slides")}
    return replace(new.finished(faces, np.array(uvs), names), colors=piece.colors)


def tucked_in(parts, uncut):
    """All parts of a person, with the clothes in the order of the cast, outermost first. Where
    they are tucked in, only the `uncut` parts still have skin."""
    skin = [part for part in uncut if part.name == "Body"]
    clothes = [part for part in parts if part.name.startswith("Clothes")]
    done = {piece.name: with_tail(piece, clothes[:number], skin)
            for number, piece in enumerate(clothes) if number}
    return [done.get(part.name, part) for part in parts]
