"""What the things of the icon are made of. Runs inside Blender."""
import bpy


def shader(name):
    material = bpy.data.materials.get(name)
    if material is None:
        material = bpy.data.materials.new(name)
        material.use_nodes = True
    return material, next(n for n in material.node_tree.nodes if n.type == "BSDF_PRINCIPLED")


def matte(name, colour, roughness, glow=0.0):
    material, look = shader(name)
    look.inputs["Base Color"].default_value = (*colour, 1.0)
    look.inputs["Roughness"].default_value = roughness
    look.inputs["Emission Color"].default_value = (0.75, 0.86, 1.0, 1.0)
    look.inputs["Emission Strength"].default_value = glow
    return material


def painted(name, roughness):
    """Takes its colour from the paint on the mesh."""
    material, look = shader(name)
    paint = material.node_tree.nodes.new("ShaderNodeVertexColor")
    paint.layer_name = "Paint"
    material.node_tree.links.new(paint.outputs["Color"], look.inputs["Base Color"])
    look.inputs["Roughness"].default_value = roughness
    return material


def sea():
    material = painted("Sea", 0.22)
    _, look = shader("Sea")
    look.inputs["Coat Weight"].default_value = 0.6
    look.inputs["Coat Roughness"].default_value = 0.12
    nodes, links = material.node_tree.nodes, material.node_tree.links
    waves, bump = nodes.new("ShaderNodeTexNoise"), nodes.new("ShaderNodeBump")
    waves.inputs["Scale"].default_value = 16.0
    waves.inputs["Detail"].default_value = 3.0
    bump.inputs["Strength"].default_value = 0.10
    bump.inputs["Distance"].default_value = 0.05
    links.new(waves.outputs[0], bump.inputs["Height"])
    links.new(bump.outputs["Normal"], look.inputs["Normal"])
    return material
