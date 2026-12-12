"""A giant wading past the mountains: a jointed body, blended into one skin by a
voxel remesh every frame, with a visor across the eyes."""
import bpy
import math
import numpy as np
from common import LAST, empty, key, mesh_object, smooth
from nodes import Tree, material

H = 62.0                        # standing height
PATH = {1: (-104, 84, -3), 246: (-70, 80, -3), LAST: (-67, 80, -3)}
STRIDE = 118                    # frames per full cycle


def capsule(name, a, b, ra, rb, parent, mat, flat=1.0):
    a, b = np.array(a, float), np.array(b, float)
    d = b - a
    L = np.linalg.norm(d)
    d /= L
    u = np.cross(d, (0, 1, 0.01)); u /= np.linalg.norm(u)
    w = np.cross(d, u)
    V, F, n, m = [], [], 20, 22
    for i in range(m):
        t = i / (m - 1)
        ang = np.pi * t
        along = -np.cos(ang)                   # -1..1
        r = ra + (rb - ra) * t
        c = a + d * (L * np.clip((along + 1) / 2, 0, 1)) + d * along * r * 0.5
        rr = r * np.sin(ang) ** 0.55
        V += [c + (u * np.cos(q) + w * np.sin(q) * flat) * rr for q in np.arange(n) * 2 * np.pi / n]
    F = [(i * n + j, i * n + (j + 1) % n, (i + 1) * n + (j + 1) % n, (i + 1) * n + j) for i in range(m - 1) for j in range(n)]
    F += [tuple(range(n))[::-1], tuple((m - 1) * n + j for j in range(n))]
    ob = mesh_object(name, V, F, mat)
    ob.parent = parent
    return ob


def joint(name, parent, loc):
    e = empty(name, loc)
    e.parent = parent
    return e


def swing(e, amp, offset=0.0, phase=0.0, lift=False):
    """Walk cycle for one joint. It settles as the mark arrives."""
    for f in range(1, LAST + 1, 6):
        s = math.sin(2 * math.pi * (f / STRIDE + phase))
        w = float(smooth(206, 246, f))
        v = offset + amp * (max(0, s) if lift else s) * (1 - 0.7 * w)
        e.rotation_euler = (0, math.radians(v), 0)          # walks along +x
        e.keyframe_insert('rotation_euler', frame=f)


def build():
    def skin(t):
        n = t.noise(t.pos(), 0.35, 8, 0.65)
        return t.principled(color=t.mix(n, (0.045, 0.055, 0.075), (0.15, 0.16, 0.19)), rough=0.62, normal=t.bump(n, 0.5, 1.0))
    mat = material('Giant', skin)
    visor = material('Visor', lambda t: t.principled(color=(0.01, 0.01, 0.01), rough=0.08, emit=(0.12, 0.62, 1.0), power=5.0))
    s = H / 62
    root = empty('GiantRoot')
    key(root, 'location', PATH, 'LINEAR')
    body = joint('GiantHips', root, (0, 0, 31 * s))
    for f in range(1, LAST + 1, 6):             # the hips rise and fall twice a cycle
        body.location = (0, 0, 31 * s + 0.9 * math.cos(4 * math.pi * f / STRIDE))
        body.keyframe_insert('location', index=2, frame=f)
    parts = [capsule('Hips', (0, -2.6, 0), (0, 2.6, 0), 3.9, 3.9, body, mat),
             capsule('Belly', (0, 0, -1), (0.6, 0, 10), 4.2, 5.0, body, mat, 1.25),
             capsule('Chest', (0.6, 0, 8), (1.0, 0, 20), 5.2, 5.6, body, mat, 1.55),
             capsule('Yoke', (0.8, -7, 19), (0.8, 7, 19), 2.9, 2.9, body, mat),
             capsule('Neck', (1.0, 0, 19), (2.0, 0, 25), 2.2, 1.9, body, mat)]
    head = joint('GiantHead', body, (2.0, 0, 26))
    parts += [capsule('Skull', (0, 0, -1.4), (0.4, 0, 4.2), 2.7, 3.0, head, mat)]
    for side, ph in ((-1, 0.0), (1, 0.5)):
        hip = joint('Hip', body, (0, 3.1 * side, -1)); swing(hip, 27, -3, ph)
        knee = joint('Knee', hip, (0, 0, -14.5)); swing(knee, 42, 4, ph + 0.28, True)
        foot = joint('Foot', knee, (0, 0, -14))
        parts += [capsule('Thigh', (0, 0, 1), (0, 0, -14), 3.5, 2.5, hip, mat), capsule('Shin', (0, 0, 0), (0, 0, -14), 2.6, 1.6, knee, mat),
                  capsule('Sole', (-1.4, 0, -0.6), (4.2, 0, -1.2), 1.5, 1.2, foot, mat)]
        sh = joint('Shoulder', body, (0.8, 8.6 * side, 19)); swing(sh, -15, 3, ph)
        el = joint('Elbow', sh, (0, 0.8 * side, -11)); swing(el, -6, -9, ph)
        parts += [capsule('Upper', (0, 0, 1.2), (0, 0.8 * side, -11), 2.7, 1.9, sh, mat), capsule('Fore', (0, 0, 0), (0, 0, -10), 1.95, 1.4, el, mat),
                  capsule('Hand', (0, 0, -9.5), (0.4, 0, -13.5), 1.5, 1.2, el, mat)]
    # blend the parts into one skin
    skin_ob = mesh_object('GiantSkin', [(0, 0, -50), (0.1, 0, -50), (0, 0.1, -50)], [(0, 1, 2)], mat)
    g = join_nodes(parts, mat)
    skin_ob.modifiers.new('Skin', 'NODES').node_group = g
    skin_ob.cycles.use_motion_blur = False      # its mesh is remade each frame
    for p in parts:
        p.hide_render = True
    V = [(math.cos(a) * r + 0.35, math.sin(a) * r, z) for z, r in ((0.95, 2.7), (1.1, 3.0), (2.4, 3.1), (2.6, 2.8)) for a in np.linspace(-1.15, 1.15, 24)]
    F = [(k * 24 + j, k * 24 + j + 1, (k + 1) * 24 + j + 1, (k + 1) * 24 + j) for k in range(3) for j in range(23)]
    v = mesh_object('GiantVisor', V, F, visor)
    v.parent = head


def join_nodes(parts, mat):
    g = bpy.data.node_groups.new('GiantSkin', 'GeometryNodeTree')
    g.interface.new_socket('Geometry', in_out='INPUT', socket_type='NodeSocketGeometry')
    g.interface.new_socket('Geometry', in_out='OUTPUT', socket_type='NodeSocketGeometry')
    t = Tree(g)
    t.node('NodeGroupInput')
    join = t.node('GeometryNodeJoinGeometry')
    for p in parts:
        o = t.node('GeometryNodeObjectInfo', {'Object': p}, transform_space='RELATIVE')
        t.t.links.new(o.outputs['Geometry'], join.inputs[0])
    vol = t.node('GeometryNodeMeshToSDFGrid', {'Mesh': join.outputs[0], 'Voxel Size': 0.42, 'Band Width': 4})
    soft = t.node('GeometryNodeSDFGridFillet', {'Grid': vol.outputs[0], 'Iterations': 5})
    me = t.node('GeometryNodeGridToMesh', {'Grid': soft.outputs[0]})
    sm = t.node('GeometryNodeSetShadeSmooth', {0: me.outputs[0]})
    t.node('NodeGroupOutput', {0: t.node('GeometryNodeSetMaterial', {'Geometry': sm.outputs[0], 'Material': mat}).outputs[0]})
    return g
