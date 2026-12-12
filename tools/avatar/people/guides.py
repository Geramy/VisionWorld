"""Takes the pictures of the guides and notes where bones and points lie in them. Runs
inside Blender; label_pictures.py writes the names on them."""
import json

import bpy
from bpy_extras.object_utils import world_to_camera_view
from mathutils import Vector

from definition import POINT_PREFIX

from . import posing
from .poses import pose
from .views import prepare, shoot

# As in views.py: around, up, metres away, height of the middle, metres high, pixels.
PLANS = {
    "front": ((0, 0, 30, 0.53, 2.0, 1100, 1100), "rest", None),
    "back": ((180, 0, 30, 0.53, 2.0, 1100, 1100), "rest", None),
    "head-front": ((0, 0, 30, 0.925, 0.36, 560, 640), "rest", (0, 0, 1.62)),
    "head-side": ((90, 0, 30, 0.925, 0.36, 560, 640), "rest", (0, -0.03, 1.62)),
    "hand": ((0, 89.9, 30, 0.8, 0.30, 900, 900), "rest", (0.79, 0.0, 1.43)),
    "arms_up": ((20, 4, 30, 0.6, 2.45, 420, 640), "arms_up", None),
    "sitting": ((40, 4, 30, 0.45, 1.9, 420, 640), "sitting", None),
    "step": ((60, 4, 30, 0.5, 2.0, 420, 640), "step", None),
    "fists": ((20, 4, 30, 0.5, 2.0, 420, 640), "fists", None),
}
SMALL = (12, 2, 1.0, 0.914, 0.25, 220, 240)
# Shapes that only make sense with an open jaw.
WITH_JAW = ("mouthClose", "tongueOut")


def take(file, folder, definition):
    scene, rig, meshes = prepare(file)
    folder.mkdir(parents=True, exist_ok=True)
    notes = {}
    for name, (view, kind, centre) in PLANS.items():
        turns, up = ({}, 0.0) if kind == "rest" else pose(kind)
        posing.apply(rig, turns, (0, up, 0))
        shoot(scene, view, definition["height"], folder / f"{name}.png", centre)
        notes[name] = {"size": view[5:], "bones": bones_in(scene, rig), "points": points_in(scene)}
    for shape in ["rest", *definition.shapes]:
        shapes = {} if shape == "rest" else {shape: 1.0}
        if shape in WITH_JAW:
            shapes["jawOpen"] = 1.0 if shape == "mouthClose" else 0.5
        turns, moves = posing.express(meshes, shapes, rig, definition["drives"])
        posing.apply(rig, turns, (0, 0, 0), moves)
        shoot(scene, SMALL, definition["height"], folder / f"shape-{shape}.png")
    (folder / "notes.json").write_text(json.dumps(notes), encoding="utf-8")


def seen(scene, place):
    at = world_to_camera_view(scene, scene.camera, Vector(place))
    return [at.x * scene.render.resolution_x, (1 - at.y) * scene.render.resolution_y]


def bones_in(scene, rig):
    return {bone.name: seen(scene, rig.matrix_world @ bone.head) for bone in rig.pose.bones}


def points_in(scene):
    bpy.context.view_layer.update()
    return {thing.name[len(POINT_PREFIX):]: seen(scene, thing.matrix_world.translation)
            for thing in bpy.data.objects if thing.name.startswith(POINT_PREFIX)}

