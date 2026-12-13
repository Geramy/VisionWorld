"""Makes the same part with fewer triangles. Runs inside Blender."""
import bpy
import numpy as np
from mathutils.bvhtree import BVHTree

from .parts import Part, barycentric, normals_of, stiff

KEPT = "kept"
# The two sides of a fold, or two legs, may lie closer together than points move. This much
# further away, in metres, is better than a place that faces the other way.
WRONG_WAY = 0.05
# A normal that differs more from the new surface than this cosine would shade it wrongly.
AGREE = 0.6
STIFF = ("Teeth", "Eyes")


def count(part):
    return sum(len(face) - 2 for face in part.faces)


def triangles_of(faces):
    return [(face[0], face[i], face[i + 1]) for face in faces for i in range(1, len(face) - 1)]


def area(part):
    corners = part.points[[[corner[0] for corner in triangle] for triangle in triangles_of(part.faces)]]
    return np.linalg.norm(np.cross(corners[:, 1] - corners[:, 0], corners[:, 2] - corners[:, 0]), axis=1).sum() / 2


def thin(part, wanted, kept=(), bends=0.0):
    """`kept` are places of points that must stay, such as the seam at the neck. The more `bends`,
    the more points stay where several bones pull."""
    now = count(part)
    if now <= wanted:
        return part
    mesh = bpy.data.meshes.new(part.name)
    mesh.from_pydata(part.points.tolist(), [], [[corner[0] for corner in face] for face in part.faces])
    layer = mesh.uv_layers.new(name="UVMap")
    layer.data.foreach_set("uv", np.array([part.uvs[c[1]] for face in part.faces for c in face]).ravel())
    thing = bpy.data.objects.new(part.name, mesh)
    bpy.context.collection.objects.link(thing)
    modifier = thing.modifiers.new("Fewer", "DECIMATE")
    modifier.use_collapse_triangulate = True
    modifier.ratio = wanted / now
    if len(kept):
        away = np.linalg.norm(part.points[:, None] - np.asarray(kept)[None], axis=2).min(axis=1)
        group = thing.vertex_groups.new(name=KEPT)
        group.add([int(point) for point in np.nonzero(away < 0.012)[0]], 1.0, "REPLACE")
        modifier.vertex_group, modifier.invert_vertex_group = KEPT, True
        modifier.vertex_group_factor = 1000.0
    elif bends:
        group = thing.vertex_groups.new(name=KEPT)
        for point, share in enumerate(1 - (part.weights ** 2).sum(axis=1)):
            group.add([point], float(share), "REPLACE")
        modifier.vertex_group, modifier.invert_vertex_group = KEPT, True
        modifier.vertex_group_factor = bends
    bpy.context.view_layer.update()
    fewer = thing.evaluated_get(bpy.context.evaluated_depsgraph_get()).to_mesh()
    points, uvs = np.empty(len(fewer.vertices) * 3), np.empty(len(fewer.loops) * 2)
    fewer.vertices.foreach_get("co", points)
    fewer.uv_layers[0].data.foreach_get("uv", uvs)
    faces = [[(fewer.loops[i].vertex_index, i) for i in face.loop_indices] for face in fewer.polygons]
    thing.to_mesh_clear()
    bpy.data.objects.remove(thing)
    return carried_over(part, points.reshape(-1, 3), faces, uvs.reshape(-1, 2))


def closest_alike(tree, point, normal):
    """The closest place that also faces about the same way."""
    nearest = tree.find_nearest(point)
    around = tree.find_nearest_range(point, nearest[3] + WRONG_WAY)
    place, _, index, _ = min([nearest, *around],
                             key=lambda found: found[3] + WRONG_WAY * (1 - found[1].dot(normal)) / 2)
    return place, index


def carried_over(part, points, faces, uvs):
    """Takes weights, shapes and normals from the closest place on the full mesh."""
    triangles = [[corner[0] for corner in triangle] for triangle in triangles_of(part.faces)]
    tree = BVHTree.FromPolygons(part.points.tolist(), triangles)
    corners, shares = [], []
    own = normals_of(points, faces)
    for point, normal in zip(points, own):
        place, index = closest_alike(tree, point, normal)
        corners.append(triangles[index])
        shares.append(np.clip(barycentric(np.array(place), part.points[triangles[index]]), 0, 1))
    corners, shares = np.array(corners), np.array(shares)
    shares /= shares.sum(axis=1, keepdims=True)

    def mixed(values):
        return np.einsum("ij,ijk->ik", shares, values[corners])

    weights = stiff(mixed(part.weights), faces) if part.name in STIFF else mixed(part.weights)
    least = np.sort(weights, axis=1)[:, -4][:, None]
    weights = np.where(weights >= np.maximum(least, 1e-3), weights, 0)
    normals = mixed(part.normals)
    apart = np.einsum("ij,ij->i", normals, own) < AGREE * np.linalg.norm(normals, axis=1)
    normals[apart] = own[apart]
    numbers = None
    if part.numbers is not None:
        # Only points that did not move keep their number.
        closest = corners[np.arange(len(points)), shares.argmax(axis=1)]
        same = np.linalg.norm(part.points[closest] - points, axis=1) < 1e-5
        numbers = np.where(same, part.numbers[closest], -1)
    return Part(part.name, points, normals / np.linalg.norm(normals, axis=1, keepdims=True), faces, uvs,
                weights / weights.sum(axis=1, keepdims=True), part.material,
                *({name: mixed(offsets) for name, offsets in moves.items()} for moves in (part.shapes, part.slides)),
                numbers)


def shared_out(parts, wanted, worth):
    """How many triangles each part may have: nobody more than it has, the rest by worth."""
    low, high = 0.0, float(max(count(part) for part in parts))
    for _ in range(40):
        middle = (low + high) / 2
        total = sum(min(count(part), middle * worth.get(part.name, 1)) for part in parts)
        low, high = (middle, high) if total < wanted else (low, middle)
    return {part.name: int(min(count(part), low * worth.get(part.name, 1))) for part in parts}
