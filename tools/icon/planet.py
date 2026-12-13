"""The small round planet of the icon: land, sea, trees and clouds. Runs inside Blender."""
import random

import bpy
from mathutils import Matrix, Vector, noise

from surfaces import matte, painted, sea

PEAK = Vector((-0.30, -0.42, 0.80)).normalized()
SHOULDER = Vector((-0.62, -0.46, 0.60)).normalized()
# Where land rises out of the sea: direction, width and height.
LANDS = [
    (Vector((-0.42, -0.55, 0.72)).normalized(), 0.62, 0.20),
    (Vector((-0.62, -0.72, 0.05)).normalized(), 0.42, 0.15),
    (Vector((0.62, -0.72, -0.30)).normalized(), 0.34, 0.15),
    (Vector((0.70, -0.25, 0.62)).normalized(), 0.30, 0.13),
    (Vector((-0.10, -0.80, -0.62)).normalized(), 0.26, 0.11),
]
SAND, GRASS, WOOD = (0.84, 0.62, 0.30), (0.16, 0.46, 0.09), (0.05, 0.28, 0.09)
ROCK, SNOW = (0.24, 0.20, 0.23), (0.86, 0.91, 1.0)


def smooth(low, high, value):
    t = min(max((value - low) / (high - low), 0.0), 1.0)
    return t * t * (3 - 2 * t)


def mix(a, b, t):
    return tuple(x + (y - x) * t for x, y in zip(a, b))


def height_at(way):
    """Metres above the sea of a planet with a radius of one."""
    rough = noise.fractal(way * 2.6 + Vector((3.1, 0.7, 5.2)), 1.0, 2.0, 5)
    land = -0.10
    for middle, width, tall in LANDS:
        away = way.angle(middle) / width
        land = max(land, tall * (1.0 - away * away) + 0.02)
    height = min(land, 0.11) * 0.55 + rough * 0.045
    peak = max(0.0, 1.0 - way.angle(PEAK) / 0.46)
    shoulder = max(0.0, 1.0 - way.angle(SHOULDER) / 0.32)
    ridge = 1.0 - 2.0 * abs(noise.noise(way * 9.0))
    mountain = max((0.5 * peak + 0.5 * smooth(0.0, 1.0, peak)) ** 1.4 * 0.50,
                   (0.5 * shoulder + 0.5 * smooth(0.0, 1.0, shoulder)) ** 1.4 * 0.30)
    return height + mountain * (1.0 + 0.22 * ridge)


def colour_at(way, height, steep):
    colour = mix(SAND, GRASS, smooth(0.012, 0.022, height))
    woods = smooth(0.02, 0.25, noise.noise(way * 4.0 + Vector((9, 2, 4))))
    colour = mix(colour, WOOD, woods * smooth(0.02, 0.035, height) * 0.8)
    colour = mix(colour, ROCK, max(smooth(0.10, 0.15, height), smooth(0.62, 0.85, steep)
                                   * smooth(0.05, 0.08, height)))
    return mix(colour, SNOW, smooth(0.20, 0.225, height + 0.02 * noise.noise(way * 14)))


def ball(name, radius, parts):
    bpy.ops.mesh.primitive_ico_sphere_add(subdivisions=parts, radius=radius)
    thing = bpy.context.object
    thing.name = name
    bpy.ops.object.shade_smooth()
    return thing


def paint(mesh, colours):
    layer = mesh.color_attributes.new("Paint", "FLOAT_COLOR", "POINT")
    for index, colour in enumerate(colours):
        layer.data[index].color = (*colour, 1.0)


def make_land():
    land = ball("Land", 1.0, 8)
    ways = [vertex.co.normalized() for vertex in land.data.vertices]
    heights = [height_at(way) for way in ways]
    for vertex, way, height in zip(land.data.vertices, ways, heights):
        vertex.co = way * (1.0 + height)
    land.data.update()
    steep = [1.0 - max(0.0, v.normal.dot(way)) for v, way in zip(land.data.vertices, ways)]
    paint(land.data, [colour_at(*each) for each in zip(ways, heights, (s * 3 for s in steep))])
    land.data.materials.append(painted("Land", 0.85))
    return land


def make_sea():
    water = ball("Sea", 1.0, 7)
    shallow, middle, deep = (0.16, 0.78, 0.78), (0.02, 0.42, 0.72), (0.01, 0.16, 0.50)
    colours = []
    for vertex in water.data.vertices:
        depth = -height_at(vertex.co.normalized())
        colour = mix(shallow, middle, smooth(0.0, 0.035, depth))
        colours.append(mix(colour, deep, smooth(0.03, 0.09, depth)))
    paint(water.data, colours)
    water.data.materials.append(sea())
    return water


def make_trees(count=230):
    chance = random.Random(7)
    leaves = [matte("Leaves light", (0.10, 0.36, 0.08), 0.8), matte("Leaves", (0.03, 0.22, 0.08), 0.8)]
    trees = []
    while len(trees) < count:
        way = Vector([chance.gauss(0, 1) for _ in range(3)]).normalized()
        height = height_at(way)
        wooded = noise.noise(way * 4.0 + Vector((9, 2, 4)))
        if way.y > 0.35 or not 0.030 < height < 0.10 or wooded < 0.02:
            continue
        tall = chance.uniform(0.055, 0.095)
        bpy.ops.mesh.primitive_cone_add(vertices=24, radius1=tall * 0.42, radius2=0.004, depth=tall)
        tree = bpy.context.object
        bpy.ops.object.shade_smooth()
        tree.matrix_world = (Matrix.Translation(way * (1.0 + height + tall * 0.42))
                             @ way.to_track_quat("Z", "Y").to_matrix().to_4x4())
        tree.data.materials.append(chance.choice(leaves))
        trees.append(tree)
    return trees


def make_cloud(name, place, size, heaps):
    """A heap of balls with a flat bottom, melted into one. `heaps` holds how far along the
    cloud each ball is, and its radius."""
    parts = []
    for along, radius in heaps:
        bpy.ops.mesh.primitive_uv_sphere_add(
            segments=64, ring_count=32, radius=radius * size,
            location=(along * size, 0.0, radius * 0.62 * size))
        parts.append(bpy.context.object)
    bpy.ops.object.select_all(action="DESELECT")
    for part in parts:
        part.select_set(True)
    bpy.context.view_layer.objects.active = parts[0]
    bpy.ops.object.join()
    bpy.ops.object.transform_apply(location=True, rotation=True, scale=True)
    cloud = bpy.context.object
    cloud.name = name
    for vertex in cloud.data.vertices:
        vertex.co.z = max(vertex.co.z, 0.0)
    remesh = cloud.modifiers.new("Melt", "REMESH")
    remesh.mode, remesh.voxel_size, remesh.use_smooth_shade = "VOXEL", size * 0.016, True
    soft = cloud.modifiers.new("Soften", "SMOOTH")
    soft.iterations, soft.factor = 12, 0.5
    cloud.location = place
    cloud.data.materials.append(matte("Cloud", (0.93, 0.95, 1.0), 0.95, glow=0.06))
    return cloud


def make_clouds():
    wide = [(-0.78, 0.17), (-0.46, 0.29), (-0.05, 0.43), (0.36, 0.33), (0.70, 0.20)]
    small = [(-0.50, 0.19), (-0.14, 0.36), (0.27, 0.28), (0.56, 0.16)]
    return [make_cloud("Cloud low", (0.36, -1.30, -0.70), 0.70, wide),
            make_cloud("Cloud left", (-0.90, -1.02, -0.20), 0.44, small),
            make_cloud("Cloud high", (0.74, -0.95, 0.60), 0.42, wide[::-1])]
