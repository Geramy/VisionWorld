"""Lays the pieces of a garment flat, as they were cut from the cloth. Runs inside Blender."""
import bpy
import numpy as np


def mesh_object(name, points, faces):
    mesh = bpy.data.meshes.new(name)
    mesh.from_pydata(np.asarray(points).tolist(), [], [list(map(int, face)) for face in faces])
    thing = bpy.data.objects.new(name, mesh)
    bpy.context.collection.objects.link(thing)
    return thing


def laid_flat(points, faces, ahead):
    """Where each point lies on the table, in metres, with as little stretching as possible.
    `ahead` are two points whose line shall lie upright, the first one above."""
    used, numbers = np.unique(faces, return_inverse=True)
    thing = mesh_object("Panel", points[used], numbers.reshape(faces.shape))
    mesh = thing.data
    layer = mesh.uv_layers.new(name="Flat").name
    bpy.context.view_layer.objects.active = thing
    thing.select_set(True)
    bpy.ops.object.mode_set(mode="EDIT")
    bpy.ops.mesh.select_all(action="SELECT")
    bpy.ops.uv.select_all(action="SELECT")
    bpy.ops.uv.unwrap(method="MINIMUM_STRETCH", iterations=40, margin=0.0)
    bpy.ops.object.mode_set(mode="OBJECT")
    found, corners = np.empty(len(mesh.loops) * 2), np.empty(len(mesh.loops), int)
    thing.data.uv_layers[layer].data.foreach_get("uv", found)
    mesh.loops.foreach_get("vertex_index", corners)
    flat = np.empty((len(used), 2))
    flat[corners] = found.reshape(-1, 2)
    bpy.data.objects.remove(thing)
    real, lies = points[used][numbers.reshape(faces.shape)], flat[numbers.reshape(faces.shape)]
    flat *= np.sqrt(area(real) / area(lies))
    first, second = (flat[np.searchsorted(used, number)] for number in ahead)
    up = (first - second) / np.linalg.norm(first - second)
    flat = flat @ np.array([[up[1], up[0]], [-up[0], up[1]]])
    result = np.full((len(points), 2), np.nan)
    result[used] = flat - flat.min(axis=0)
    return result


def area(corners):
    if corners.shape[-1] == 2:
        corners = np.concatenate([corners, np.zeros((*corners.shape[:-1], 1))], axis=-1)
    return np.linalg.norm(np.cross(corners[:, 2] - corners[:, 0], corners[:, 3] - corners[:, 1]), axis=1).sum() / 2
