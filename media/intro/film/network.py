"""The mesh: lemon-yellow links that race between places in the world and settle
into the hexagon of the Lemonade Nexus mark, carried by a lemon that rises
where the sun went down."""
import bpy
import math
import numpy as np
from common import (DARK_GREEN, HEX_LOCK, LAST, LEAF, LEMON, LINKS_A, LINKS_B, LIME, add, empty, key,
                    mesh_object)
from nodes import material
import terrain

HOME, U = (0.0, 7.0, 21.2), 0.0335      # centre of the mark and size of one logo unit
HEX = [(0, 134), (116, 67), (116, -67), (0, -134), (-116, -67), (-116, 67)]
WORLD = [(-70, 0, 33), (-122, 96, 66), (-52, 132, 78), (60, 138, 88), (72, 92, 53), (72, 34, 29), (34, -52, 29), (-33, -88, 30), (122, 100, 60), (-112, 104, 58)]


def glow(name, color, power, fade=None, lamp=False, flow=False):
    """Plain emission; `flow` sends brighter pulses along a tube."""
    def build(t):
        v = t.node('ShaderNodeValue')
        v.outputs[0].default_value = power
        if fade:
            key(v.outputs[0], 'default_value', {f: power * k for f, k in fade.items()})
        p = v.outputs[0]
        if flow:
            u = t.sep(t.node('ShaderNodeTexCoord').outputs['UV'])[0]
            along = t.m('FRACT', t.m('SUBTRACT', t.m('MULTIPLY', u, 1.5), t.m('MULTIPLY', t.group('Env').outputs['Time'], 0.9)))
            p = t.m('MULTIPLY', p, t.m('ADD', 0.75, t.m('MULTIPLY', t.m('POWER', t.m('ADD', 0.5, t.m('MULTIPLY', t.m('COSINE', t.m('MULTIPLY', along, 2 * math.pi)), 0.5)), 12.0), 4.0)))
        return t.emission(color, p)
    return material(name, build, haze=False, lamp=lamp)


def tube(name, pts, r, mat, f0=None, f1=None, parent=None):
    """A round tube through pts, drawn from its start to its end."""
    cu = bpy.data.curves.new(name, 'CURVE')
    cu.dimensions, cu.bevel_depth, cu.bevel_resolution, cu.use_fill_caps = '3D', r, 4, True
    sp = cu.splines.new('POLY')
    sp.points.add(len(pts) - 1)
    for p, q in zip(sp.points, pts):
        p.co = (*q, 1)
    cu.materials.append(mat)
    ob = add(bpy.data.objects.new(name, cu))
    ob.parent = parent
    if f0 is not None:
        key(cu, 'bevel_factor_end', {f0: 0.0, f1: 1.0}, 'SINE', 'EASE_IN_OUT')
        ob.hide_render = True
        ob.keyframe_insert('hide_render', frame=1)
        ob.hide_render = False
        ob.keyframe_insert('hide_render', frame=int(f0))
    return ob


def ball(name, r, loc, mat, f=None, parent=None):
    n, m = 32, 17
    V = [(r * math.sin(math.pi * i / (m - 1)) * math.cos(2 * math.pi * j / n), r * math.sin(math.pi * i / (m - 1)) * math.sin(2 * math.pi * j / n), r * math.cos(math.pi * i / (m - 1))) for i in range(m) for j in range(n)]
    ob = mesh_object(name, V, [(i * n + j, (i + 1) * n + j, (i + 1) * n + (j + 1) % n, i * n + (j + 1) % n) for i in range(m - 1) for j in range(n)], mat)
    ob.location, ob.parent = loc, parent
    if f:
        key(ob, 'scale', {1: (0, 0, 0), f: (0, 0, 0), f + 6: (1.35,) * 3, f + 13: (1, 1, 1)})
    return ob


def lemon_profile():
    """Upper outline of the mark's lemon as (x, radius), from its SVG path."""
    out = []
    for a, b, c, d in (((-305, 0), (-296, 16), (-276, 30), (-252, 42)), ((-252, 42), (-236, 236), (236, 236), (252, 42)), ((252, 42), (276, 30), (296, 16), (305, 0))):
        for t in np.linspace(0, 1, 70 if b[1] > 100 else 12, endpoint=False):
            out.append([(1 - t) ** 3 * a[i] + 3 * (1 - t) ** 2 * t * b[i] + 3 * (1 - t) * t * t * c[i] + t ** 3 * d[i] for i in (0, 1)])
    return np.array(out + [[305, 0]]) * 0.93 * U


def build_lemon(root):
    tilt = empty('LemonTilt')
    tilt.parent, tilt.rotation_euler = root, (0, math.radians(-20), 0)
    prof = lemon_profile()
    k = np.ones(9) / 9                          # soften the necks so light rolls over them
    prof[:, 1] = np.maximum(np.convolve(np.pad(prof[:, 1], 4, 'edge'), k, 'valid'), 0) * (np.abs(prof[:, 0]) < 305 * .93 * U - 1e-4)
    n = 96
    a = np.arange(n) * 2 * np.pi / n
    V = np.concatenate([np.stack([np.full(n, x), np.cos(a) * r, np.sin(a) * r], -1) for x, r in prof])
    F = [(i * n + j, i * n + (j + 1) % n, (i + 1) * n + (j + 1) % n, (i + 1) * n + j) for i in range(len(prof) - 1) for j in range(n)]

    def peel(t):
        c = t.node('ShaderNodeTexCoord').outputs['Object']
        pores = t.node('ShaderNodeTexVoronoi', {'Vector': c, 'Scale': 3.4, 'Randomness': 0.9}).outputs['Distance']
        lump = t.noise(c, 0.5, 3)
        v = t.node('ShaderNodeValue')
        key(v.outputs[0], 'default_value', {1: 0.0, LINKS_A + 14: 1.6, LINKS_B - 6: 0.75, HEX_LOCK + 2: 0.6, HEX_LOCK + 18: 0.22})
        col = t.mix(lump, (1.0, 0.67, 0.005), (1.0, 0.80, 0.02))
        return t.principled(color=col, rough=0.28, coat=0.55, coat_rough=0.12, sss=0.35, sss_r=(1.0, 0.75, 0.05), sss_s=1.2,
                            normal=t.bump(t.m('ADD', t.m('MULTIPLY', t.step(pores, 0.0, 0.30), 0.6), t.m('MULTIPLY', lump, 1.5)), 0.35, 0.12),
                            emit=(1.0, 0.64, 0.01), power=v.outputs[0])
    mesh_object('Lemon', V, F, material('Peel', peel, haze=False)).parent = tilt
    # leaf: a cupped blade along the outline of the mark's leaf
    L, W = [], []
    for i in range(25):
        u = i / 24
        x, z = 26 + 250 * u, 186 + 104 * u + 34 * math.sin(math.pi * u)
        w = 50 * math.sin(math.pi * min(1, u ** 0.85)) ** 0.8
        for j in range(9):
            q = j / 4 - 1
            L.append(((x - 0.45 * w * q) * U, (-0.35 * w * (1 - q * q) + 12) * U, (z + w * q) * U))
    LF = [(i * 9 + j, i * 9 + j + 1, (i + 1) * 9 + j + 1, (i + 1) * 9 + j) for i in range(24) for j in range(8)]

    def leaf(t):
        u = t.node('ShaderNodeTexCoord').outputs['Object']
        return t.principled(color=t.mix(t.noise(u, 1.2, 3), LEAF, LIME), rough=0.35, coat=0.4, sss=0.2, sss_r=LIME, sss_s=0.3, emit=LEAF, power=0.35)
    lf = mesh_object('Leaf', L, LF, material('Leaf', leaf, haze=False))
    lf.parent = tilt
    m = lf.modifiers.new('Thick', 'SOLIDIFY')
    m.thickness = 0.10
    wood = material('Stem', lambda t: t.principled(color=(0.19, 0.10, 0.006), rough=0.7), haze=False)
    tube('Stem', [(14 * U, 0, 168 * U), (12 * U, 0, 190 * U), (20 * U, 0, 206 * U)], 0.42, wood, parent=tilt)
    return prof


def skin(x, z, prof, lift):
    """Point on the near side of the lemon behind logo position (x, z)."""
    c, s = math.cos(math.radians(20)), math.sin(math.radians(20))
    lx, lz = x * c + z * s, -x * s + z * c
    r = float(np.interp(lx, prof[:, 0], prof[:, 1]))
    return (x, -math.sqrt(max(r * r - lz * lz, 0)) - lift, z)


def build_mark():
    root = empty('Mark')
    x, y, z = HOME
    key(root, 'location', {1: (-14, 210, -30), LINKS_A: (-12, 190, -18), LINKS_A + 16: (-9, 140, 17), LINKS_B + 4: (x, y, z + 0.9), LINKS_B + 22: (x, y, z), LAST: (x, y, z)})
    key(root, 'rotation_euler', {LINKS_A - 4: (0, 0, -2.6), LINKS_B + 2: (0, 0, 0.05), LAST: (0, 0, -0.04)})
    prof = build_lemon(root)
    green = material('MeshGreen', lambda t: t.principled(color=DARK_GREEN, metal=0.4, rough=0.25, coat=0.6), haze=False)
    hot = glow('MeshLight', (1.0, 0.93, 0.62), 9.0)
    white = material('NodeWhite', lambda t: t.principled(color=(1, 1, 1), rough=0.2, emit=(1.0, 0.96, 0.84), power=3.0), haze=False)
    core = glow('NodeCore', LEMON, 14.0)
    P = [(a * U, b * U) for a, b in HEX]
    for i in range(6):
        a, b = P[i], P[(i + 1) % 6]
        f = LINKS_B
        for q0, q1, g, (f0, f1) in ((a, b, 'Edge', (f, f + 8)), ((0, 0), a, 'Spoke', (f - 1, f + 7))):
            line = [(q0[0] + (q1[0] - q0[0]) * u, q0[1] + (q1[1] - q0[1]) * u) for u in np.linspace(0, 1, 18)]
            tube(g + 'Back', [skin(*p, prof, 0.18) for p in line], 0.23, green, f0, f1, root)
            tube(g + 'Light', [skin(*p, prof, 0.40) for p in line], 0.075, hot, f0, f1, root)
        n = skin(*a, prof, 0.35)
        ball('NodeRim', 1.16 * 28 * U, (n[0], n[1] + 0.2, n[2]), green, f - 5, root)
        ball('Node', 28 * U, (n[0], n[1] - 0.14, n[2]), white, f - 5, root)
    n = skin(0, 0, prof, 0.35)
    ball('Centre', 50 * U, n, green, LINKS_B - 7, root)
    ball('CentreCore', 25 * U, (0, n[1] - 1.05, 0), core, LINKS_B - 7, root)
    return prof


def arc(a, b, lift, n=40):
    a, b = np.array(a, float), np.array(b, float)
    u = np.linspace(0, 1, n)[:, None]
    return a + (b - a) * u + np.array([0, 0, 1.0]) * lift * 4 * u * (1 - u)


def build():
    link = glow('Link', LEMON, 16.0, {LINKS_A: 1.0, HEX_LOCK: 1.0, HEX_LOCK + 6: 1.5, HEX_LOCK + 30: 0.45}, flow=True)
    node = glow('WorldNode', (1.0, 0.55, 0.06), 22.0, {LINKS_A: 1.0, HEX_LOCK: 1.0, HEX_LOCK + 30: 0.7})
    ring = [0, 1, 9, 2, 3, 8, 4, 5, 6, 7, 0]
    for i in range(len(ring) - 1):
        a, b = WORLD[ring[i]], WORLD[ring[i + 1]]
        f = LINKS_A - 8 + i * 2.2
        tube(f'World{i}', arc(a, b, 0.10 * math.dist(a, b)), 0.17, link, f, f + 17)
    for i, p in enumerate(WORLD):
        ball(f'WorldNode{i}', 0.85, p, node, LINKS_A - 10 + i)
    # six links feed the mark, one to each node; the lowest climbs from the title
    prof = build_mark()
    xs = np.concatenate([np.array([(v.co.x, v.co.z) for v in o.data.vertices]) for o in bpy.data.objects if o.name.startswith('VisionWorld')])
    top = xs[(xs[:, 0] > 1.0) & (xs[:, 1] > xs[:, 1].max() - 0.8)]
    dot = top[top[:, 0] < top[:, 0].min() + 1.4]   # of the i in the middle of the name
    corner = (float(dot[:, 0].min() + dot[:, 0].max()) / 2, 0.0, float(dot[:, 1].max()) + 0.5)
    ball('TitleNode', 0.42, corner, node, LINKS_A + 8)
    print('link rises from', corner)
    feeds = ((WORLD[3], 4), (WORLD[4], 9), (WORLD[5], 5), (corner, 0), (WORLD[0], 1), (WORLD[2], 5))
    for i, (h, (src, lift)) in enumerate(zip(HEX, feeds)):
        n = skin(h[0] * U, h[1] * U, prof, 0.35)
        tube(f'Feed{i}', arc(src, [HOME[k] + n[k] for k in range(3)], lift), 0.12, link, LINKS_A + 10 + i, LINKS_B - 4)
