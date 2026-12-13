"""Follows the steps of docs/create/Avatars.md for a body from an empty file: a robot of simple parts.
  Blender --background --factory-startup --python tools/guide/make_robot.py -- <robot.glb> [picture.jpg]
"""
import sys
from pathlib import Path

import bmesh
import bpy
from mathutils import Matrix, Vector

TEMPLATE = Path(__file__).resolve().parents[1] / "avatar/template/template.blend"
# Below the ring, and with the finest sides of a limb in metres: across and deep.
TRUNK = {"hips": (0.26, 0.17), "spine": (0.22, 0.15), "chest": (0.28, 0.18), "upperChest": (0.30, 0.19)}
LIMBS = {"UpperArm": 0.085, "LowerArm": 0.07, "Hand": 0.07, "UpperLeg": 0.13, "LowerLeg": 0.10, "Foot": 0.08}
FINGERS = ("Thumb", "Index", "Middle", "Ring", "Little")
BLUE, GREY = (0.16, 0.42, 0.66), (0.75, 0.78, 0.82)


def append_template():
    """File > Append: the skeleton with its points, the head and the body."""
    with bpy.data.libraries.load(str(TEMPLATE)) as (there, wanted):
        wanted.objects = list(there.objects)
    for thing in wanted.objects:
        bpy.context.scene.collection.objects.link(thing)


def keep_only_ring(body):
    """The open edge at the top of the body and the faces beside it stay, all else goes."""
    mesh = bmesh.new()
    mesh.from_mesh(body.data)
    height = max(vertex.co.z for vertex in mesh.verts)
    ring = {vertex for edge in mesh.edges if edge.is_boundary for vertex in edge.verts if vertex.co.z > height - 0.08}
    keep = {vertex for one in ring for face in one.link_faces for vertex in face.verts}
    bmesh.ops.delete(mesh, geom=[vertex for vertex in mesh.verts if vertex not in keep], context="VERTS")
    mesh.to_mesh(body.data)
    mesh.free()


def part(bone, wide, deep, material):
    """A box with round edges from one joint to the next, which follows that one bone."""
    way = bone.tail_local - bone.head_local
    bpy.ops.mesh.primitive_cube_add(size=1)
    box = bpy.context.object
    turn = way.to_track_quat("Z", "Y").to_matrix().to_4x4()
    middle = Matrix.Translation((bone.head_local + bone.tail_local) / 2)
    box.data.transform(middle @ turn @ Matrix.Diagonal((wide, deep, way.length * 0.96, 1)))
    edge = box.modifiers.new("Edge", "BEVEL")
    edge.width, edge.segments = min(wide, deep) * 0.2, 2
    bpy.ops.object.modifier_apply(modifier=edge.name)
    box.data.materials.append(material)
    group = box.vertex_groups.new(name=bone.name)
    group.add(range(len(box.data.vertices)), 1, "ADD")
    return box


def painted(name, color):
    material = bpy.data.materials.new(name)
    material.use_nodes = True
    shader = next(node for node in material.node_tree.nodes if node.type == "BSDF_PRINCIPLED")
    shader.inputs["Base Color"].default_value = (*color, 1)
    shader.inputs["Roughness"].default_value = 0.4
    material.diffuse_color = (*color, 1)
    return material


def build(skeleton, body):
    blue, grey = painted("Blue", BLUE), painted("Grey", GREY)
    bones, parts = skeleton.data.bones, []
    for name, (wide, deep) in TRUNK.items():
        parts.append(part(bones[name], wide, deep, blue))
    for side in ("left", "right"):
        for name, wide in LIMBS.items():
            parts.append(part(bones[side + name], wide, wide * 0.8, blue if name.startswith("Upper") else grey))
        for finger in FINGERS:
            for bone in (one for one in bones if one.name.startswith(side + finger) and "Metacarpal" not in one.name):
                parts.append(part(bone, 0.016, 0.016, grey))
    bpy.ops.object.select_all(action="DESELECT")
    for one in (*parts, body):
        one.select_set(True)
    bpy.context.view_layer.objects.active = body
    bpy.ops.object.join()


def picture(file):
    scene = bpy.context.scene
    camera = bpy.data.objects.new("Eye", bpy.data.cameras.new("Eye"))
    scene.collection.objects.link(camera)
    way = Vector((0.45, -1, 0.15)).normalized()
    camera.location = Vector((0, 0, 0.9)) + way * 5
    camera.rotation_euler = (-way).to_track_quat("-Z", "Y").to_euler()
    camera.data.type, camera.data.ortho_scale = "ORTHO", 2.1
    scene.camera, scene.render.engine = camera, "BLENDER_WORKBENCH"
    scene.display.shading.light, scene.display.shading.color_type = "STUDIO", "MATERIAL"
    scene.display.shading.show_cavity = True
    scene.view_settings.view_transform = "Standard"
    scene.world = scene.world or bpy.data.worlds.new("World")
    scene.world.color = (0.80, 0.84, 0.89)
    scene.render.resolution_x, scene.render.resolution_y = 1000, 900
    scene.render.image_settings.file_format, scene.render.image_settings.quality = "JPEG", 88
    scene.render.filepath = str(Path(file).resolve())
    bpy.ops.render.render(write_still=True)


def main():
    words = sys.argv[sys.argv.index("--") + 1:]
    bpy.ops.object.select_all(action="SELECT")
    bpy.ops.object.delete()
    append_template()
    skeleton, body = bpy.data.objects["VWSkeleton"], bpy.data.objects["Body"]
    keep_only_ring(body)
    build(skeleton, body)
    bpy.ops.export_scene.gltf(filepath=str(Path(words[0]).resolve()), export_format="GLB", export_animations=False)
    if len(words) > 1:
        picture(words[1])


main()
