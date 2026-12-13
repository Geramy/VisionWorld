"""Draws the app's icon and writes the asset catalogue for all systems.

  Blender --background --factory-startup --python tools/icon/draw_icon.py -- <folder.xcassets> [samples]
"""
import pathlib
import sys
import tempfile

import bpy
from mathutils import Vector

sys.path.insert(0, str(pathlib.Path(__file__).resolve().parent))
import catalogue  # noqa: E402
import pictures  # noqa: E402
import planet  # noqa: E402

SIZE = 1024


def set_up(samples):
    bpy.ops.wm.read_factory_settings(use_empty=True)
    scene = bpy.context.scene
    scene.render.engine = "CYCLES"
    scene.cycles.samples = samples
    scene.cycles.seed = 1
    scene.cycles.use_denoising = True
    scene.render.resolution_x = scene.render.resolution_y = SIZE
    scene.render.film_transparent = True
    scene.render.image_settings.file_format = "PNG"
    scene.render.image_settings.color_mode = "RGBA"
    scene.view_settings.view_transform = "Standard"
    scene.world = bpy.data.worlds.new("Sky")
    scene.world.use_nodes = True
    light = next(n for n in scene.world.node_tree.nodes if n.type == "BACKGROUND")
    light.inputs["Color"].default_value = (0.42, 0.62, 1.0, 1.0)
    light.inputs["Strength"].default_value = 0.55
    return scene


def add_light(name, place, size, strength, colour, shines=True):
    light = bpy.data.lights.new(name, "AREA")
    light.size, light.energy, light.color = size, strength, colour
    thing = bpy.data.objects.new(name, light)
    thing.location = place
    thing.visible_glossy = shines
    thing.rotation_euler = (-Vector(place)).to_track_quat("-Z", "Y").to_euler()
    bpy.context.scene.collection.objects.link(thing)


def add_camera(scene):
    camera = bpy.data.objects.new("Camera", bpy.data.cameras.new("Camera"))
    camera.data.lens = 103
    camera.location = (0.0, -9.6, 1.1)
    camera.rotation_euler = (Vector((0, 0, 0.06)) - camera.location).to_track_quat("-Z", "Y").to_euler()
    scene.collection.objects.link(camera)
    scene.camera = camera


def render(scene, shown, hidden, path):
    """Hidden things still throw their shadows."""
    for thing in shown:
        thing.visible_camera = True
    for thing in hidden:
        thing.visible_camera = False
    scene.render.filepath = str(path)
    bpy.ops.render.render(write_still=True)
    return pictures.read(path)


def main():
    wanted = sys.argv[sys.argv.index("--") + 1:]
    samples = int(wanted[1]) if len(wanted) > 1 else 256
    scene = set_up(samples)
    add_camera(scene)
    add_light("Sun", (-5.0, -5.5, 6.0), 2.0, 1000, (1.0, 0.91, 0.76))
    add_light("Evening", (4.5, 5.0, 2.5), 3.0, 700, (1.0, 0.62, 0.50), shines=False)
    ground = [planet.make_land(), planet.make_sea(), *planet.make_trees()]
    clouds = planet.make_clouds()
    with tempfile.TemporaryDirectory() as folder:
        folder = pathlib.Path(folder)
        middle = render(scene, ground, clouds, folder / "middle.png")
        front = render(scene, clouds, ground, folder / "front.png")
    catalogue.write(pathlib.Path(wanted[0]), pictures.sky(SIZE), pictures.air(middle), front)


if __name__ == "__main__":
    main()
