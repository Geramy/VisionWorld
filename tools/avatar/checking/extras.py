"""Face shapes, attachment points and what the body costs."""
import difflib
import struct

from definition import POINT_PREFIX

from .geometry import angle, axis, length, place, subtract
from .messages import finding, some
from .skin import min_distance

MOVES = 1e-5


def check_shapes(model, definition):
    head = model.mesh("Head")
    if not head:
        return
    wanted = definition.shapes
    plain = {simple(name): name for name in wanted}
    found, unknown, empty = set(), set(), set()
    ring = [tuple(point["position"]) for point in definition["neckSeam"]["points"]]
    for mesh in (mesh for mesh in model.meshes if mesh.level == 0):
        for name in mesh.shape_names:
            if name not in wanted:
                right = plain.get(simple(name))
                if right:
                    yield finding("shape_renamed", found=name, wanted=right)
                    found.add(right)
                else:
                    unknown.add(name)
                continue
            moves = max((max(map(abs, row)) for row in mesh.offsets(name)), default=0)
            (found if moves > MOVES else empty).add(name)
    edge = [number for number, point in enumerate(head.points) if min_distance(point, ring) < 0.001]
    for name in head.shape_names:
        if name in wanted and edge:
            offsets = head.offsets(name)
            away = max((length(offsets[number]) for number in edge if number < len(offsets)), default=0)
            if away > definition["limits"]["seam"]:
                yield finding("shape_seam", shape=name, away=away * 1000)
    empty -= found
    missing = [name for name in wanted if name not in found and name not in empty]
    for kind, names in (("shape_missing", missing), ("shape_unknown", sorted(unknown)), ("shape_empty", sorted(empty))):
        if names:
            yield finding(kind, count=len(names), shapes=some(names))


def simple(name):
    """So that eyeBlink_L, EyeBlinkLeft and eyeblinkleft are the same."""
    for end, full in (("_L", "Left"), ("_R", "Right"), (".L", "Left"), (".R", "Right")):
        if name.endswith(end):
            name = name[:-2] + full
    return name.replace("_", "").replace(" ", "").lower()


def check_points(model, definition):
    wanted = definition.points
    for name in model.points:
        if name not in wanted:
            close = difflib.get_close_matches(name.lower().replace(" ", "_"), wanted, 1)
            hint = f" Did you mean {POINT_PREFIX}{close[0]}?" if close else ""
            yield finding("point_unknown", found=POINT_PREFIX + name, hint=hint)
    has = [("Head" if belongs_to_head(point, definition) else "Body") for point in wanted.values()]
    missing = [name for (name, _), part in zip(wanted.items(), has) if name not in model.points and model.mesh(part)]
    if missing:
        yield finding("point_missing", count=len(missing), points=some(missing))
    size = 1.0
    if {"hips", "head"} <= set(model.bones):
        size = model.position("head")[1] / definition.position("head")[1]
    for name, node in model.points.items():
        if name not in wanted:
            continue
        point, parent = wanted[name], model.parent_bone(node)
        if parent != point["parent"]:
            yield finding("point_parent", point=name, found=parent or "nothing", wanted=point["parent"])
            continue
        here = subtract(place(model.matrices[node]), model.position(parent))
        usual = [value * size for value in subtract(point["position"], definition.position(parent))]
        away = length(subtract(here, usual))
        if away > definition["limits"]["point_distance"] * size:
            yield finding("point_far", point=name, away=away * 100)
        turned = max(angle(axis(model.matrices[node], 2), point["forward"]), angle(axis(model.matrices[node], 1), point["up"]))
        if turned > 45:
            yield finding("point_turned", point=name, degrees=turned)


def belongs_to_head(point, definition):
    return point["parent"] == "head" or "head" in definition.ancestors(point["parent"])


def check_budgets(model, definition):
    budgets = definition["budgets"]
    if model.size > budgets["file_megabytes"] * 1e6:
        yield finding("file_size", megabytes=model.size / 1e6, most=budgets["file_megabytes"])
    for number, level in enumerate(definition.levels()):
        count = sum(mesh.triangles for mesh in model.meshes if mesh.level == number)
        if count > level["triangles"]:
            yield finding("triangles", level=level["name"], count=count, most=level["triangles"])
        if count == 0 and number and level["like"] == level["name"] and model.mesh("Head") and model.mesh("Body"):
            yield finding("level_missing", level=level["name"], suffix=level["suffix"])
    most = budgets["levels"][0]["texture"]
    for image in model.glb.list("images"):
        if "bufferView" in image:
            wide, high = picture_size(model.glb.view(image["bufferView"])[0])
            if max(wide, high) > most:
                yield finding("texture", picture=image.get("name", "without a name"), wide=wide, high=high, most=most)


def picture_size(data):
    """Of a PNG or JPEG file; 0 x 0 for anything else."""
    if data[:8] == b"\x89PNG\r\n\x1a\n":
        return struct.unpack(">II", data[16:24])
    at = 2
    while data[:2] == b"\xff\xd8" and at + 9 < len(data):
        kind, size = data[at + 1], struct.unpack(">H", data[at + 2:at + 4])[0]
        if 0xC0 <= kind <= 0xCF and kind not in (0xC4, 0xC8, 0xCC):
            high, wide = struct.unpack(">HH", data[at + 5:at + 9])
            return wide, high
        at += 2 + size
    return 0, 0
