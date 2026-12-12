"""Puts an armature into a pose given as the turns that BodyPose holds. Runs inside Blender."""
import bpy
from mathutils import Matrix, Quaternion, Vector

from .skirts import HELPERS, placed_helpers

TO_BLENDER = Matrix(((1, 0, 0), (0, 0, -1), (0, 1, 0)))


def turn(axis, degrees):
    """A turn about an axis of the body: x to the person's left, y up, z forward."""
    from math import radians
    return Quaternion(Vector(axis), radians(degrees))


# What a relaxed person does. Every other pose starts from it.
STANDING = {"leftUpperArm": turn((0, 0, 1), -72), "rightUpperArm": turn((0, 0, 1), 72),
            "leftLowerArm": turn((0, 1, 0), -16), "rightLowerArm": turn((0, 1, 0), 16),
            "leftHand": turn((1, 0, 0), 0), "rightHand": turn((1, 0, 0), 0)}
for _side, _sign in (("left", -1), ("right", 1)):
    for _finger, _bend in (("Index", 12), ("Middle", 16), ("Ring", 20), ("Little", 24)):
        for _part, _share in (("Proximal", 1), ("Intermediate", 1.5), ("Distal", 0.8)):
            STANDING[f"{_side}{_finger}{_part}"] = turn((0, 0, 1), _sign * _bend * _share)


def placed_bones(bones, turns, hips=(0, 0, 0), moves=None):
    """Where each bone is and how it is turned, in the axes of the body. `bones` are (name,
    place at rest, parent or None), parents first; `turns` maps bones to their turn against
    the parent, and `moves` to how far they move."""
    moves, rests, placed = moves or {}, {}, {}
    for name, rest, parent in bones:
        rests[name], own = rest, turns.get(name, Quaternion()).to_matrix()
        if parent is None:
            placed[name] = (rest + Vector(hips), own)
        else:
            spot, whole = placed[parent]
            placed[name] = (spot + whole @ (rest - rests[parent] + moves.get(name, Vector())), whole @ own)
    if HELPERS[0] in placed:
        placed |= placed_helpers(placed, rests)
    return placed


def apply(rig, turns, hips=(0, 0, 0), moves=None):
    """Puts the armature into the pose of placed_bones."""
    placed = placed_bones([(bone.name, TO_BLENDER.transposed() @ bone.head_local, bone.parent and bone.parent.name)
                           for bone in rig.data.bones], turns, hips, moves)
    for bone in rig.data.bones:
        spot, whole = placed[bone.name]
        at = Matrix.Translation(TO_BLENDER @ spot) @ (TO_BLENDER @ whole @ TO_BLENDER.transposed()).to_4x4()
        rig.pose.bones[bone.name].matrix = (
            at @ Matrix.Translation(-bone.head_local) @ bone.matrix_local)
        bpy.context.view_layer.update()
    return placed


def express(meshes, shapes, rig, drives):
    """Sets face shapes by name, and the bones that go with them. Returns their turns."""
    for mesh in meshes:
        if mesh.data.shape_keys:
            for key in mesh.data.shape_keys.key_blocks[1:]:
                key.value = shapes.get(key.name, 0.0)
    turns, moves = {}, {}
    for drive in drives:
        amount = shapes.get(drive["shape"], 0.0)
        if amount:
            turns[drive["bone"]] = turns.get(drive["bone"], Quaternion()) @ turn(drive["turn"], drive["degrees"] * amount)
            moves[drive["bone"]] = moves.get(drive["bone"], Vector()) + Vector(drive["move"]) * amount
    return turns, moves
