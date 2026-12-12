"""Do the points follow the bones, and do head and body meet at the neck?"""
from .geometry import angle, length, subtract
from .messages import finding


def check_weights(model, definition):
    most = definition["budgets"]["bones_per_point"]
    for mesh in model.meshes:
        if mesh.skin is None or not mesh.has("JOINTS_0"):
            yield finding("no_skin", mesh=mesh.name)
            continue
        if mesh.has("JOINTS_1"):
            yield finding("too_many_weights", mesh=mesh.name, most=most)
        loose = sum(1 for shares in mesh.weights if sum(shares.values()) < 0.5)
        if loose:
            yield finding("unweighted", mesh=mesh.name, count=loose)


class Ring:
    """The points of a mesh that lie on the ring at the neck."""

    def __init__(self, model, mesh, places, reach):
        self.mesh = mesh
        names = [model.name(joint) for joint in model.skins[mesh.skin]["joints"]]
        near = [number for number, point in enumerate(mesh.points)
                if min_distance(point, places) < reach]
        self.found = []
        for place in places:
            best = min(near, key=lambda number: length(subtract(mesh.points[number], place)), default=None)
            if best is None:
                self.found.append((None, None, {}))
            else:
                self.found.append((mesh.points[best], mesh.normals[best] if mesh.normals else None,
                                   {names[joint]: share for joint, share in mesh.weights[best].items()}))


def min_distance(point, places):
    return min(abs(point[0] - p[0]) + abs(point[1] - p[1]) + abs(point[2] - p[2]) for p in places)


def check_seam(model, definition):
    head, body = model.mesh("Head"), model.mesh("Body")
    standard = definition["neckSeam"]["points"]
    places = [tuple(point["position"]) for point in standard]
    limit = definition["limits"]["seam"]
    usable = [mesh for mesh in (head, body) if mesh and mesh.skin is not None and mesh.has("JOINTS_0")]
    if len(usable) == 2:
        own = open_edge(head)
        if not own:
            own = places
        apart = distances(Ring(model, body, own, 0.05), own)
        wrong = [away for away in apart if away > limit]
        if wrong:
            yield finding("seam_open", count=len(wrong), total=len(own), away=max(wrong) * 1000)
            return
        yield from compare(model, head, body, own)
        if max(distances(Ring(model, head, places, 0.05), places)) > limit:
            yield finding("seam_own")
        return
    for mesh in usable:
        ring = Ring(model, mesh, places, 0.05)
        wrong = [away for away in distances(ring, places) if away > limit]
        if wrong:
            yield finding("seam_moved", mesh=mesh.name, count=len(wrong), total=len(places), away=max(wrong) * 1000)
            continue
        yield from against(mesh.name, ring.found, [(p["position"], p["normal"], p["weights"]) for p in standard])


def distances(ring, places):
    return [length(subtract(point, place)) if point else 0.05 for (point, _, _), place in zip(ring.found, places)]


def compare(model, head, body, places):
    yield from against(body.name, Ring(model, body, places, 0.05).found, Ring(model, head, places, 0.05).found)


def against(name, found, wanted):
    different, turned = 0, 0.0
    for (_, normal, weights), (_, other_normal, other_weights) in zip(found, wanted):
        if any(abs(weights.get(bone, 0) - other_weights.get(bone, 0)) > 0.03
               for bone in set(weights) | set(other_weights)):
            different += 1
        if normal and other_normal:
            turned = max(turned, angle(normal, other_normal))
    if different:
        yield finding("seam_weights", mesh=name, count=different)
    if turned > 5:
        yield finding("seam_normals", mesh=name, degrees=turned)


def open_edge(mesh):
    """The places of the lowest open edge of the head: where the body begins."""
    joined, sides = {}, {}
    numbers = [joined.setdefault(tuple(round(value, 5) for value in point), len(joined)) for point in mesh.points]
    first = 0
    for part in mesh.parts:
        indices = mesh._glb.values(part["indices"])[0]
        for at in range(0, len(indices), 3):
            corners = [numbers[first + indices[at + side]] for side in range(3)]
            for side in range(3):
                key = frozenset((corners[side], corners[(side + 1) % 3]))
                sides[key] = sides.get(key, 0) + 1
        first += mesh._glb.list("accessors")[part["attributes"]["POSITION"]]["count"]
    places = {number: place for place, number in joined.items()}
    neighbours = {}
    for key, count in sides.items():
        if count == 1 and len(key) == 2:
            a, b = key
            neighbours.setdefault(a, []).append(b)
            neighbours.setdefault(b, []).append(a)
    if not neighbours:
        return []
    lowest = min(neighbours, key=lambda number: places[number][1])
    seen, todo = {lowest}, [lowest]
    while todo:
        for other in neighbours[todo.pop()]:
            if other not in seen:
                seen.add(other)
                todo.append(other)
    return [places[number] for number in seen]
