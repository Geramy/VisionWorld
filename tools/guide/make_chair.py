"""Makes the example of the guide for makers, a chair with three versions, and its pictures:
  Blender --background --factory-startup --python tools/guide/make_chair.py -- <folder for pictures>
"""
import sys
from math import radians
from pathlib import Path

import bpy
import numpy as np
from mathutils import Matrix, Vector

ROOT = Path(__file__).resolve().parents[2]
FILE = ROOT / "docs/create/examples/chair.glb"
# How long the picture is on the wood. At 512 points that is 0.6 mm for each.
PICTURE_METRES = 0.30
PICTURE_POINTS = 512
# Middle, size and which way the grain runs, in metres with z up. It looks along -y.
LEGS = [(x * 0.19, y * 0.19, 0.22, 0.04, 0.04, 0.44) for x in (-1, 1) for y in (-1, 1)]
SEAT = [(0, 0, 0.455, 0.44, 0.44, 0.03)]
BACK = [(x * 0.19, 0.205, 0.67, 0.04, 0.03, 0.40) for x in (-1, 1)]
RAILS = [(0, 0.205, 0.83, 0.34, 0.02, 0.07), (0, 0.205, 0.64, 0.34, 0.02, 0.05)]
BARS = [(0, y * 0.19, 0.40, 0.34, 0.025, 0.06) for y in (-1, 1)] + [(x * 0.19, 0, 0.40, 0.025, 0.34, 0.06) for x in (-1, 1)]
VERSIONS = {"Chair": (LEGS + SEAT + BACK + RAILS + BARS, 0.004, 1),
            "Chair_LOD1": (LEGS + SEAT + BACK + RAILS + BARS, 0, 0),
            "Chair_LOD2": (LEGS + SEAT + [(0, 0.205, 0.67, 0.42, 0.03, 0.40)], 0, 0)}


def wood():
    """Our own picture of wood, which meets itself at every edge."""
    side = np.arange(PICTURE_POINTS) / PICTURE_POINTS * 2 * np.pi
    along, across = np.meshgrid(side, side)
    random = np.random.default_rng(7)
    rings = sum(np.sin(n * across + 0.6 * np.sin(along + random.uniform(0, 6)) + random.uniform(0, 6)) / n ** 0.7
                for n in (3, 5, 9, 14, 22, 37, 60))
    fibers = np.fft.irfft2(np.fft.rfft2(random.normal(size=along.shape)) *
                           np.exp(-(np.fft.rfftfreq(PICTURE_POINTS)[None, :] * 60) ** 2), s=along.shape)
    tone = np.clip(0.5 + 0.11 * rings + 2.2 * fibers, 0, 1)[..., None]
    color = np.array([0.36, 0.20, 0.10]) * (1 - tone) + np.array([0.66, 0.43, 0.24]) * tone
    image = bpy.data.images.new("wood", PICTURE_POINTS, PICTURE_POINTS)
    image.pixels.foreach_set(np.dstack([color, np.ones(along.shape)]).astype(np.float32).ravel())
    image.pack()
    return image


def wooden(image):
    material = bpy.data.materials.new("Wood")
    material.use_nodes = True
    nodes = material.node_tree
    shader = next(node for node in nodes.nodes if node.type == "BSDF_PRINCIPLED")
    picture = nodes.nodes.new("ShaderNodeTexImage")
    picture.image = image
    nodes.links.new(picture.outputs["Color"], shader.inputs["Base Color"])
    shader.inputs["Roughness"].default_value = 0.6
    return material


def lay_picture(mesh):
    """From the three sides, with the grain along the longest one."""
    layer = mesh.uv_layers.active or mesh.uv_layers.new(name="UVMap")
    for polygon in mesh.polygons:
        axis = max(range(3), key=lambda i: abs(polygon.normal[i]))
        flat = [i for i in range(3) if i != axis]
        for loop in polygon.loop_indices:
            point = mesh.vertices[mesh.loops[loop].vertex_index].co
            layer.data[loop].uv = [point[i] / PICTURE_METRES for i in reversed(flat)]


def chair(name, parts, edge, steps, material):
    built = []
    for x, y, z, wide, deep, high in parts:
        bpy.ops.mesh.primitive_cube_add(size=1)
        part = bpy.context.object
        part.data.transform(Matrix.Translation(Vector((x, y, z))) @ Matrix.Diagonal((wide, deep, high, 1)))
        if edge:
            bevel = part.modifiers.new("Edge", "BEVEL")
            bevel.width, bevel.segments = edge, steps
            bpy.ops.object.modifier_apply(modifier=bevel.name)
        built.append(part)
    bpy.ops.object.select_all(action="DESELECT")
    for part in built:
        part.select_set(True)
    bpy.context.view_layer.objects.active = built[0]
    bpy.ops.object.join()
    whole = bpy.context.object
    whole.name = whole.data.name = name
    whole.data.materials.clear()
    whole.data.materials.append(material)
    lay_picture(whole.data)
    if edge:
        bpy.ops.object.shade_auto_smooth(angle=radians(40))
        for modifier in list(whole.modifiers):
            bpy.ops.object.modifier_apply(modifier=modifier.name)
    return whole


def triangles(thing):
    thing.data.calc_loop_triangles()
    return len(thing.data.loop_triangles)


def colored(name, color):
    material = bpy.data.materials.new(name)
    material.diffuse_color = (*color, 1)
    return material


def with_lines(thing, thickness):
    """A copy that shows its triangles."""
    copy = thing.copy()
    copy.data = thing.data.copy()
    bpy.context.collection.objects.link(copy)
    copy.modifiers.new("Triangles", "TRIANGULATE")
    lines = copy.modifiers.new("Lines", "WIREFRAME")
    lines.thickness, lines.use_replace, lines.use_even_offset, lines.offset = thickness, True, False, 0
    copy.data.materials.clear()
    copy.data.materials.append(colored("Line", (0.02, 0.03, 0.06)))
    return copy


def picture(file, things, size, middle, width):
    scene = bpy.context.scene
    for one in bpy.data.objects:
        one.hide_render = one not in things
    camera = bpy.data.objects.get("Eye") or bpy.data.objects.new("Eye", bpy.data.cameras.new("Eye"))
    if camera.name not in scene.collection.objects:
        scene.collection.objects.link(camera)
    camera.hide_render, camera.data.type, camera.data.ortho_scale = False, "ORTHO", width
    way = Vector((0, -1, 0.42)).normalized()
    camera.location = Vector(middle) + way * 6
    camera.rotation_euler = (-way).to_track_quat("-Z", "Y").to_euler()
    scene.camera = camera
    scene.render.engine = "BLENDER_WORKBENCH"
    scene.display.shading.light, scene.display.shading.color_type = "STUDIO", "MATERIAL"
    scene.display.shading.show_cavity = True
    scene.view_settings.view_transform = "Standard"
    scene.world = scene.world or bpy.data.worlds.new("World")
    scene.world.color = (0.80, 0.84, 0.89)
    scene.render.resolution_x, scene.render.resolution_y = size
    scene.render.image_settings.file_format = "JPEG"
    scene.render.image_settings.quality = 88
    scene.render.filepath = str(file)
    bpy.ops.render.render(write_still=True)


def main():
    folder = Path(sys.argv[sys.argv.index("--") + 1]).resolve()
    bpy.ops.object.select_all(action="SELECT")
    bpy.ops.object.delete()
    material = wooden(wood())
    made = {name: chair(name, *how, material) for name, how in VERSIONS.items()}
    FILE.parent.mkdir(parents=True, exist_ok=True)
    bpy.ops.export_scene.gltf(filepath=str(FILE), export_format="GLB", export_animations=False)
    print("TRIANGLES", {name: triangles(thing) for name, thing in made.items()})

    plain = colored("Plain", (0.80, 0.62, 0.42))
    turn = Matrix.Rotation(radians(28), 4, "Z")
    shown = []
    for at, thing in enumerate(made.values()):
        thing.data.materials[0] = plain
        thing.data.transform(Matrix.Translation((0.85 * (at - 1), 0, 0)) @ turn)
        shown += [thing, with_lines(thing, 0.003)]
    picture(folder / "chair-versions.jpg", shown, (1500, 640), (0, 0, 0.44), 2.6)
    good, heavy = made["Chair"], made["Chair"].copy()
    heavy.data = good.data.copy()
    bpy.context.collection.objects.link(heavy)
    heavy.data.transform(Matrix.Translation((0.85, 0, 0)))
    heavy.modifiers.new("Cut", "SUBSURF").subdivision_type = "SIMPLE"
    heavy.modifiers["Cut"].render_levels = heavy.modifiers["Cut"].levels = 2
    bpy.context.view_layer.objects.active = heavy
    bpy.ops.object.modifier_apply(modifier="Cut")
    print("TRIANGLES", {"heavy": triangles(heavy)})
    picture(folder / "chair-good-bad.jpg", [good, shown[1], heavy, with_lines(heavy, 0.002)], (1200, 720),
            (-0.425, 0, 0.44), 1.9)


main()
