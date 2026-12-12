"""Lets the face shapes of a .blend move the jaw and the eyes, as the app does it. Runs
inside Blender."""
import math

from mathutils import Vector

from .scene import to_blender

SMALLEST = 1e-5


def drive_bones(scene):
    """Every shape of the head also moves all other meshes that have it."""
    head = next(thing for thing in scene.armature.children if thing.name == "Head")
    for thing in scene.armature.children:
        keys = thing.type == "MESH" and thing != head and thing.data.shape_keys
        for key in keys.key_blocks[1:] if keys else ():
            add_driver(key, "value", -1, [(key.name, 1.0)], head)
    bones = {}
    for drive in scene.definition["drives"]:
        bones.setdefault(drive["bone"], []).append(drive)
    for name, drives in bones.items():
        pose, rest = scene.armature.pose.bones[name], scene.armature.data.bones[name].matrix_local.to_3x3()
        pose.rotation_mode = "XYZ"
        turns, moves = [[], [], []], [[], [], []]
        for drive in drives:
            axis = rest.transposed() @ Vector(to_blender(drive["turn"])) * math.radians(drive["degrees"])
            move = rest.transposed() @ Vector(to_blender(drive["move"]))
            for channel in range(3):
                if abs(axis[channel]) > SMALLEST:
                    turns[channel].append((drive["shape"], axis[channel]))
                if abs(move[channel]) > SMALLEST:
                    moves[channel].append((drive["shape"], move[channel]))
        for path, channels in (("rotation_euler", turns), ("location", moves)):
            for channel, terms in enumerate(channels):
                if terms:
                    add_driver(pose, path, channel, terms, head)


def add_driver(thing, path, channel, terms, head):
    driver = thing.driver_add(path, channel).driver
    driver.type = "SCRIPTED"
    for number, (shape, _) in enumerate(terms):
        variable = driver.variables.new()
        variable.name = f"s{number}"
        target = variable.targets[0]
        target.id_type, target.id = "KEY", head.data.shape_keys
        target.data_path = f'key_blocks["{shape}"].value'
    driver.expression = " + ".join(f"s{number} * {amount:.6f}" for number, (_, amount) in enumerate(terms))
