"""Builds people and templates in Blender and saves them. Runs inside Blender."""
import bpy
import numpy as np
from mathutils import Matrix, Vector

from definition import POINT_PREFIX

from .colors import PIECE

POINT_NUMBER = "_VWPOINT"
ARMATURE = "VWSkeleton"


def to_blender(points):
    """From y up, looking along z, to Blender's z up, looking along -y."""
    points = np.asarray(points, float)
    return np.stack([points[..., 0], -points[..., 2], points[..., 1]], axis=-1)


def clear():
    bpy.ops.wm.read_factory_settings(use_empty=True)


class Scene:
    def __init__(self, definition, positions):
        self.definition, self.positions = definition, positions
        self.armature = self._add_armature()

    def _add_armature(self):
        data = bpy.data.armatures.new(ARMATURE)
        rig = bpy.data.objects.new(ARMATURE, data)
        bpy.context.collection.objects.link(rig)
        bpy.context.view_layer.objects.active = rig
        bpy.ops.object.mode_set(mode="EDIT")
        for record in self.definition["bones"]:
            bone = data.edit_bones.new(record["name"])
            bone.head = to_blender(self.positions[record["name"]])
            bone.tail = to_blender(self._end_of(record))
            # So that the local z axis looks up for arms and forward for the others.
            bone.align_roll(Vector((0, 0, 1)) if abs(bone.vector.normalized().z) < 0.6 else Vector((0, -1, 0)))
            if record["parent"]:
                bone.parent = data.edit_bones[record["parent"]]
        for helper in self.definition["helpers"]:
            if helper["name"] in self.positions:
                bone = data.edit_bones.new(helper["name"])
                bone.head = to_blender(self.positions[helper["name"]])
                bone.tail = bone.head - Vector((0, 0, 0.1))
                bone.parent = data.edit_bones[helper["parent"]]
        bpy.ops.object.mode_set(mode="OBJECT")
        data.display_type = "STICK"
        return rig

    def _end_of(self, record):
        name, start = record["name"], self.positions[record["name"]]
        next_one = {"hips": "spine", "spine": "chest", "chest": "upperChest", "upperChest": "neck", "neck": "head"}
        for side in ("left", "right"):
            next_one |= {side + a: side + b for a, b in (
                ("Shoulder", "UpperArm"), ("UpperArm", "LowerArm"), ("LowerArm", "Hand"), ("LowerArmTwist", "Hand"),
                ("Hand", "MiddleProximal"), ("UpperLeg", "LowerLeg"), ("LowerLeg", "Foot"), ("Foot", "Toes"),
                ("ThumbMetacarpal", "ThumbProximal"), ("ThumbProximal", "ThumbDistal"))}
            for finger in ("Index", "Middle", "Ring", "Little"):
                parts = [side + finger + part for part in ("Metacarpal", "Proximal", "Intermediate", "Distal")]
                next_one |= dict(zip(parts, parts[1:]))
        if name in next_one:
            return self.positions[next_one[name]]
        if name == "head":
            return start + [0, 0.12, 0]
        if name == "jaw":
            return start + [0, -0.045, 0.06]
        if name.endswith("Eye"):
            return start + [0, 0, 0.02]
        if name.endswith("Toes"):
            return start + [0, 0, 0.05]
        before = self.positions[record["parent"]]
        return start + (start - before) * 0.8  # The last joints of the fingers.

    def add_points(self, places):
        """`places` maps names to positions."""
        for point in self.definition["points"]:
            empty = bpy.data.objects.new(POINT_PREFIX + point["name"], None)
            empty.empty_display_type = "ARROWS"
            empty.empty_display_size = 0.04
            bpy.context.collection.objects.link(empty)
            empty.parent = self.armature
            empty.parent_type = "BONE"
            empty.parent_bone = point["parent"]
            forward, up = np.array(point["forward"], float), np.array(point["up"], float)
            # In Blender, as in an object made there, z is up and -y is forward.
            axes = np.column_stack([np.cross(up, forward), -forward, up])
            turn = np.column_stack([to_blender(axes[:, column]) for column in range(3)])
            bpy.context.view_layer.update()
            empty.matrix_world = (Matrix.Translation(to_blender(places[point["name"]]))
                                  @ Matrix(turn.tolist()).to_4x4())

    def add_part(self, part, material):
        mesh = bpy.data.meshes.new(part.name)
        mesh.from_pydata(to_blender(part.points).tolist(), [], [[c[0] for c in face] for face in part.faces])
        layer = mesh.uv_layers.new(name="UVMap")
        layer.data.foreach_set("uv", np.array([part.uvs[c[1]] for face in part.faces for c in face]).ravel())
        if part.numbers is not None:
            numbers = mesh.attributes.new(POINT_NUMBER, "FLOAT", "POINT")
            numbers.data.foreach_set("value", part.numbers.astype(float))
        if part.colors is not None:
            colors = mesh.color_attributes.new(name="Color", type="BYTE_COLOR", domain="POINT")
            # Blender wants them as light, not as they look.
            colors.data.foreach_set("color_srgb", np.column_stack([part.colors, np.ones(len(part.colors))]).ravel())
        if part.pieces is not None:
            pieces = mesh.attributes.new(PIECE, "FLOAT", "POINT")
            pieces.data.foreach_set("value", part.pieces.astype(float))
        mesh.polygons.foreach_set("use_smooth", np.ones(len(mesh.polygons), bool))
        mesh.normals_split_custom_set_from_vertices(to_blender(part.normals).tolist())
        mesh.materials.append(material)
        thing = bpy.data.objects.new(part.name, mesh)
        bpy.context.collection.objects.link(thing)
        self._add_weights(thing, part)
        self._add_shapes(thing, part)
        thing.parent = self.armature
        thing.modifiers.new(ARMATURE, "ARMATURE").object = self.armature
        return thing

    def _add_weights(self, thing, part):
        for column, name in enumerate(self.definition.drawn(self.positions)):
            used = np.nonzero(part.weights[:, column])[0]
            if len(used):
                group = thing.vertex_groups.new(name=name)
                for point in used:
                    group.add([int(point)], float(part.weights[point, column]), "REPLACE")

    def _add_shapes(self, thing, part):
        if not part.shapes:
            return
        thing.shape_key_add(name="Basis", from_mix=False)
        for name in self.definition.shapes:
            if name in part.shapes and np.abs(part.shapes[name]).max() > 1e-5:
                key = thing.shape_key_add(name=name, from_mix=False)
                key.value = 0.0
                key.data.foreach_set("co", to_blender(part.points + part.shapes[name]).ravel())


def add_material(name, color=(1, 1, 1), color_image=None, normal_image=None, cutoff=None, rough=0.6, thin=False):
    """`cutoff` is how solid a see-through picture must be to be drawn; 0 blends it."""
    material = bpy.data.materials.new(name)
    if not material.node_tree:
        material.use_nodes = True
    nodes, links = material.node_tree.nodes, material.node_tree.links
    surface = next(node for node in nodes if node.type == "BSDF_PRINCIPLED")
    surface.inputs["Roughness"].default_value = rough
    surface.inputs["Base Color"].default_value = (*color, 1)
    material.use_backface_culling = cutoff is None and not thin
    if color_image:
        picture = nodes.new("ShaderNodeTexImage")
        picture.image = color_image
        links.new(picture.outputs["Color"], surface.inputs["Base Color"])
        if cutoff == 0:
            links.new(picture.outputs["Alpha"], surface.inputs["Alpha"])
        elif cutoff:
            cut = nodes.new("ShaderNodeMath")
            cut.operation = "GREATER_THAN"
            cut.inputs[1].default_value = cutoff
            links.new(picture.outputs["Alpha"], cut.inputs[0])
            links.new(cut.outputs["Value"], surface.inputs["Alpha"])
    if normal_image:
        picture = nodes.new("ShaderNodeTexImage")
        picture.image = normal_image
        normal_image.colorspace_settings.name = "Non-Color"
        bumps = nodes.new("ShaderNodeNormalMap")
        links.new(picture.outputs["Color"], bumps.inputs["Color"])
        links.new(bumps.outputs["Normal"], surface.inputs["Normal"])
    return material


def save_glb(path):
    bpy.ops.export_scene.gltf(
        filepath=str(path), export_format="GLB", export_yup=True, export_apply=False, export_animations=False,
        export_skins=True, export_def_bones=False, export_leaf_bone=False, export_influence_nb=4,
        export_morph=True, export_morph_normal=False, export_try_sparse_sk=True, export_attributes=True,
        export_extras=True,
        export_vertex_color="ACTIVE", export_all_vertex_colors=False,
        export_image_format="AUTO", export_rest_position_armature=True, export_cameras=False, export_lights=False)
