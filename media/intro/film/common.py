"""Timeline, palette and small helpers shared by every part of the film."""
import bpy
import math
import os
import random
import numpy as np
from mathutils import Vector

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
FPS = 30
LAST = 345                      # 11.5 s
# beats, in frames
SHIP_PASS = 98
TITLE_IN, TITLE_UP = 142, 188
SUNSET_A, SUNSET_B = 196, 262
LINKS_A, LINKS_B = 208, 250
HEX_LOCK = 256
POWER_A, POWER_B = 238, 262     # closing line rises and lights up

LEMON = (1.0, 0.75, 0.045)      # #FFE135, linear
PEEL = (0.93, 0.50, 0.008)
LEAF = (0.08, 0.43, 0.08)       # #4CAF50
LIME = (0.33, 0.60, 0.13)
ORANGE = (1.0, 0.15, 0.0)       # #FF6B00
DARK_GREEN = (0.015, 0.067, 0.042)
FONT = os.path.expanduser('~/Library/Fonts/Manrope-ExtraBold.ttf')

random.seed(11)
rng = np.random.default_rng(11)


# --- numpy noise -----------------------------------------------------------
_P = np.random.default_rng(5).permutation(512)


def _hash(ix, iy):
    a = _P[(ix & 511)]
    return _P[(a + iy) & 511] / 511.0


def vnoise(x, y):
    """Smooth value noise in 0..1."""
    x, y = np.asarray(x, float), np.asarray(y, float)
    ix, iy = np.floor(x).astype(int), np.floor(y).astype(int)
    fx, fy = x - ix, y - iy
    fx = fx ** 3 * (fx * (fx * 6 - 15) + 10)
    fy = fy ** 3 * (fy * (fy * 6 - 15) + 10)
    a = _hash(ix, iy) * (1 - fx) + _hash(ix + 1, iy) * fx
    b = _hash(ix, iy + 1) * (1 - fx) + _hash(ix + 1, iy + 1) * fx
    return a * (1 - fy) + b * fy


def fbm(x, y, octaves=5, gain=0.5, lac=2.03):
    s, a, n = 0.0, 1.0, 0.0
    for k in range(octaves):
        s = s + a * vnoise(x + 17.3 * k, y - 9.1 * k)
        n += a
        a *= gain
        x, y = (x * 0.8 - y * 0.6) * lac, (x * 0.6 + y * 0.8) * lac
    return s / n


def ridged(x, y, octaves=6):
    s, a, n, w = 0.0, 1.0, 0.0, 1.0
    for k in range(octaves):
        r = (1 - np.abs(2 * vnoise(x + 31.7 * k, y + 11.9 * k) - 1)) ** 2
        s = s + a * r * w
        w = np.clip(r * 1.6, 0, 1)
        n += a
        a *= 0.5
        x, y = (x * 0.8 - y * 0.6) * 2.07, (x * 0.6 + y * 0.8) * 2.07
    return s / n


def smooth(a, b, x):
    t = np.clip((np.asarray(x, float) - a) / (b - a), 0, 1)
    return t * t * (3 - 2 * t)


# --- objects ---------------------------------------------------------------
def add(obj):
    bpy.context.scene.collection.objects.link(obj)
    return obj


def mesh_object(name, verts, faces, mat=None, smooth_shade=True):
    me = bpy.data.meshes.new(name)
    me.from_pydata([tuple(v) for v in verts], [], [tuple(int(i) for i in f) for f in faces])
    me.polygons.foreach_set('use_smooth', [smooth_shade] * len(me.polygons))
    me.update()
    ob = add(bpy.data.objects.new(name, me))
    if mat:
        me.materials.append(mat)
    return ob


def grid_object(name, X, Y, Z, mat, attrs=None):
    """A height field from 2D arrays, with optional float attributes."""
    h, w = X.shape
    me = bpy.data.meshes.new(name)
    i = np.arange(h * w).reshape(h, w)
    quads = np.stack([i[:-1, :-1], i[:-1, 1:], i[1:, 1:], i[1:, :-1]], -1).reshape(-1, 4)
    me.vertices.add(h * w)
    me.vertices.foreach_set('co', np.stack([X, Y, Z], -1).astype('f').ravel())
    me.loops.add(quads.size)
    me.loops.foreach_set('vertex_index', quads.astype('i').ravel())
    me.polygons.add(len(quads))
    me.polygons.foreach_set('loop_start', np.arange(0, quads.size, 4).astype('i'))
    me.polygons.foreach_set('use_smooth', np.ones(len(quads), bool))
    me.update(calc_edges=True)
    for key, a in (attrs or {}).items():
        me.attributes.new(key, 'FLOAT', 'POINT').data.foreach_set('value', a.astype('f').ravel())
    me.materials.append(mat)
    return add(bpy.data.objects.new(name, me))


def empty(name, loc=(0, 0, 0)):
    e = add(bpy.data.objects.new(name, None))
    e.location = loc
    return e


# --- animation -------------------------------------------------------------
def fcurves_of(id_block):
    ad = id_block.animation_data
    if not ad or not ad.action:
        return []
    out = []
    for layer in ad.action.layers:
        for strip in layer.strips:
            bag = strip.channelbag(ad.action_slot)
            if bag:
                out.extend(bag.fcurves)
    return out


def key(target, path, frames, mode='BEZIER', easing='AUTO'):
    """key(obj, 'location', {1: (..), 50: (..)})"""
    for f, v in frames.items():
        setattr(target, path, v)
        target.keyframe_insert(path, frame=f)
    owner = target.id_data
    full = target.path_from_id(path) if target != owner else path
    for fc in fcurves_of(owner):
        if fc.data_path == full:
            for kp in fc.keyframe_points:
                kp.interpolation = mode
                kp.easing = easing
                if mode == 'BEZIER':
                    kp.handle_left_type = kp.handle_right_type = 'AUTO_CLAMPED'


def bpy_vec(v):
    return Vector((float(v[0]), float(v[1]), float(v[2])))
