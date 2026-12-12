#!/usr/bin/env python3
"""Takes pictures of a .glb the way a visitor sees it:
  Blender --background --python tools/avatar/take_pictures.py -- <file.glb> <prefix> <level> [view or view:pose or view:face ...]
"""
import math
import sys
from pathlib import Path

sys.path.insert(0, str(Path(__file__).parent))

import bpy  # noqa: E402
from mathutils import Vector  # noqa: E402

from definition import Definition  # noqa: E402
from people import posing  # noqa: E402
from people.poses import FACES, pose  # noqa: E402

# Where the camera looks from (degrees around and up, metres away), the height of the
# middle of the picture as a share of the person, how many metres the picture is high, and
# its width and height in pixels.
VIEWS = {"face": (18, 0, 1.0, 0.925, 0.36, 700, 800), "front": (0, 0, 1.0, 0.925, 0.36, 700, 800),
         "small": (12, 2, 1.0, 0.914, 0.25, 240, 260), "profile": (90, 0, 1.0, 0.925, 0.36, 700, 800), "body": (20, 4, 4.0, 0.5, 1.95, 560, 1000),
         "wide": (30, 5, 4.0, 0.56, 2.5, 700, 900), "near": (30, 2, 2.0, 0.5, 1.95, 560, 1000), "back": (200, 4, 4.0, 0.5, 1.95, 560, 1000)}


def prepare(file):
    bpy.ops.wm.read_factory_settings(use_empty=True)
    bpy.ops.import_scene.gltf(filepath=str(file))
    scene = bpy.context.scene
    for engine in ("BLENDER_EEVEE", "BLENDER_EEVEE_NEXT"):
        try:
            scene.render.engine = engine
            break
        except TypeError:
            continue
    world = scene.world = bpy.data.worlds.new("Sky")
    world.use_nodes = True
    sky = next(node for node in world.node_tree.nodes if node.type == "BACKGROUND")
    sky.inputs["Color"].default_value = (0.55, 0.66, 0.80, 1)
    sky.inputs["Strength"].default_value = 0.6
    # Where each light shines to: the sun from the front, the sky from the other side, and
    # a little from behind.
    for direction, strength, color, size in (((0.5, 0.75, -0.7), 2.4, (1, 0.96, 0.9), 0.15),
                                             ((-0.9, 0.5, -0.3), 0.7, (0.88, 0.94, 1), 0.6),
                                             ((-0.3, -0.8, -0.5), 1.0, (1, 1, 1), 0.3)):
        light = bpy.data.lights.new("Light", "SUN")
        light.energy, light.color, light.angle = strength, color, size
        lamp = bpy.data.objects.new("Light", light)
        lamp.rotation_euler = Vector(direction).to_track_quat("-Z", "Y").to_euler()
        scene.collection.objects.link(lamp)
    scene.view_settings.view_transform = "Standard"
    rig = next(thing for thing in bpy.data.objects if thing.type == "ARMATURE")
    return scene, rig, [thing for thing in bpy.data.objects if thing.type == "MESH" and thing.parent == rig]


def show_level(meshes, level):
    """The meshes of other distances stay away."""
    for mesh in meshes:
        suffix = mesh.name.rpartition("_LOD")[2] if "_LOD" in mesh.name else "0"
        mesh.hide_render = suffix != level


def shoot(scene, view, height, path, centre=None):
    around, up, away, middle, high, wide_pixels, high_pixels = view
    data = bpy.data.cameras.new("Camera")
    camera = bpy.data.objects.new("Camera", data)
    scene.collection.objects.link(camera)
    scene.camera = camera
    a, e = math.radians(around), math.radians(up)
    direction = Vector((math.sin(a) * math.cos(e), -math.cos(a) * math.cos(e), math.sin(e)))
    centre = Vector(centre) if centre else Vector((0, -0.03 if away < 2 else 0, middle * height))
    camera.location = centre + direction * away
    camera.rotation_euler = direction.to_track_quat("Z", "Y").to_euler()
    data.sensor_fit = "VERTICAL"
    data.angle = 2 * math.atan(high / 2 / away)
    data.clip_start = 0.05
    scene.render.resolution_x, scene.render.resolution_y = wide_pixels, high_pixels
    scene.render.filepath = str(path)
    bpy.ops.render.render(write_still=True)


def main():
    file, prefix, level, *views = sys.argv[sys.argv.index("--") + 1:]
    scene, rig, meshes = prepare(file)
    definition = Definition()
    height = max((mesh.matrix_world @ vertex.co).z for mesh in meshes if mesh.name.startswith("Head")
                 for vertex in mesh.data.vertices)
    show_level(meshes, level)
    views = [each for view in views for each in
             ([f"{view[:-4]}:{name}" for name in definition.shapes] if view.endswith(":all") else [view])]
    for view in views or ("face", "body"):
        view, _, kind = view.partition(":")
        faces = {**FACES, **{name: {name: 1.0} for name in definition.shapes}}
        turns, up = pose("standing" if kind in faces or not kind else kind)
        face, moves = posing.express(meshes, faces.get(kind, {}), rig, definition["drives"])
        posing.apply(rig, {**turns, **face}, (0, up, 0), moves)
        shoot(scene, VIEWS[view], height, f"{prefix}-{view}{'-' + kind if kind else ''}.png")


if __name__ == "__main__":
    main()
