"""Are all bones there, in the right order, place and pose?"""
from .geometry import angle, axis, length, place, subtract
from .messages import finding, some

MIXAMO = "mixamorig"


def check_bones(model, definition):
    wanted, found = definition.bones, model.bones
    helpers = [helper["name"] for helper in definition["helpers"]]
    other_names = {}
    for name, bone in wanted.items():
        for other in (name.lower(), (bone["mixamo"] or name).lower()):
            other_names.setdefault(other, name)
    unknown = []
    renamed = set()
    for name in found:
        if name in wanted or name in helpers:
            continue
        plain = name.rpartition(":")[2].removeprefix(MIXAMO).lower().replace(".", "").replace("_", "")
        right = other_names.get(plain)
        if right and right not in found:
            renamed.add(right)
            yield finding("bone_renamed", found=name, wanted=right)
        else:
            unknown.append(name)
    missing = [name for name in wanted if name not in found and name not in renamed]
    for name in missing:
        if wanted[name]["required"]:
            yield finding("bone_missing", bone=name)
    optional = [name for name in missing if not wanted[name]["required"]]
    if optional:
        yield finding("bone_optional", count=len(optional), bones=some(optional))
    if unknown:
        yield finding("bone_unknown", count=len(unknown), bones=some(unknown))
    for name in wanted:
        if name in found:
            above = next((bone for bone in definition.ancestors(name) if bone in found), None)
            parent = model.parent_bone(found[name])
            if parent != above and parent not in unknown and not renamed:
                yield finding("bone_parent", bone=name, found=parent or "nothing", wanted=above or "nothing")


def check_size(model, definition):
    """Units, ground and direction. Nothing else makes sense while these are wrong."""
    body, head = model.mesh("Body"), model.mesh("Head")
    low, high = definition["limits"]["height"]
    if body and head:
        # Clothes count, because the skin under them may be gone.
        heights = [p[1] for mesh in model.meshes if mesh.level == 0 for p in mesh.points]
        height = max(heights) - min(heights)
        if height > 20:
            yield finding("centimetres", height=height)
        elif not low <= height <= high:
            yield finding("height", height=height, low=low, high=high)
    if body and not body_is_huge(body):
        bottom = min(p[1] for p in body.points)
        if abs(bottom) > definition["limits"]["floor"] and not covered_feet(model, bottom):
            yield finding("floor", away=abs(bottom) * 100, side="below" if bottom < 0 else "above")
    if {"leftUpperArm", "rightUpperArm"} <= set(model.bones):
        if model.position("leftUpperArm")[0] < model.position("rightUpperArm")[0]:
            yield finding("facing")
    for bone in ("hips", "head"):
        if bone in model.bones and model.scaled(model.bones[bone]):
            yield finding("scaled", thing="The armature")
            break


def body_is_huge(body):
    return max(p[1] for p in body.points) > 20


def covered_feet(model, bottom):
    """Skin under shoes may be gone; then the shoes stand on the ground."""
    return bottom > 0 and any(mesh.level == 0 and min(p[1] for p in mesh.points) < 0.02 for mesh in model.meshes)


def check_pose(model, definition):
    limits = definition["limits"]
    chains = {}
    for name, bone in definition.bones.items():
        parent = bone["parent"]
        if parent and name in model.bones and parent in model.bones:
            usual = subtract(bone["position"], definition.position(parent))
            now = subtract(model.position(name), model.position(parent))
            if length(usual) > 0.015 and length(now) > 1e-5:
                side = name[:4] if name.startswith("left") else name[:5] if name.startswith("right") else ""
                both = chains.setdefault((definition.bones[parent]["length"], side), [0, 0])
                both[0] += length(now)
                both[1] += length(usual)
                # Where limbs begin depends on the form of the body, not on its pose.
                limb = bone["part"] == definition.bones[parent]["part"] and bone["part"] not in ("face", "torso")
                if limb and angle(usual, now) > limits["direction_degrees"]:
                    yield finding("direction", bone=parent, degrees=angle(usual, now))
    if not chains:
        return
    size = sum(now for now, _ in chains.values()) / sum(usual for _, usual in chains.values())
    low, high = limits["length"]
    for (kind, side), (now, usual) in chains.items():
        if not low <= now / usual / size <= high:
            title = definition["lengths"][kind]
            yield finding("length", part=f"{title} ({side})" if side else title, ratio=now / usual / size,
                          low=low, high=high)


def check_binding(model):
    """The pose in which the mesh was tied must be the pose of the bones in the file."""
    for mesh in model.meshes:
        if mesh.skin is None or mesh.level:
            continue
        skin = model.skins[mesh.skin]
        if "inverseBindMatrices" not in skin:
            continue
        for joint, inverse in zip(skin["joints"], model.glb.rows(skin["inverseBindMatrices"])):
            bound = undo(inverse)
            here = model.matrices[joint]
            if length(subtract(bound, place(here))) > 0.002 or turned(inverse, here):
                yield finding("not_rest", mesh=mesh.name, bone=model.name(joint))
                break


def undo(inverse):
    """Where the origin of the bone was, from its inverse matrix (columns in a row)."""
    columns = [inverse[at:at + 3] for at in (0, 4, 8)]
    size = sum(value * value for value in columns[0])
    return tuple(-sum(columns[row][k] * inverse[12 + k] for k in range(3)) / size for row in range(3))


def turned(inverse, here):
    for column in range(3):
        then = tuple(inverse[column + 4 * row] for row in range(3))
        if angle(then, axis(here, column)) > 1:
            return True
    return False
