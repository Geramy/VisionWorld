"""The sea: real moving swell near the camera that calms into a mirror in the
lagoon, with foam along the shores and round the rocks."""
import bpy
import numpy as np
from common import add, fbm, grid_object, mesh_object, smooth, vnoise, rng
from nodes import Tree, material
from scatter import scatter
import terrain

# foreground rocks: x, y, radius, height
ROCKS = [(-5.2, -196, 2.3, 2.6), (-11.5, -188, 3.4, 5.2), (6.8, -183, 2.0, 1.9), (10.5, -176, 3.6, 5.6), (-6.5, -168, 1.9, 1.5),
         (-13, -160, 4.0, 6.8), (14, -152, 3.0, 4.0), (5.0, -160, 1.1, 0.8), (-20, -140, 3.6, 4.6), (22, -134, 4.2, 5.4),
         (-28, -178, 5, 8), (30, -186, 5, 9), (-3.4, -206, 1.2, 1.0), (19, -205, 3, 4)]


def wave_nodes(ob):
    g = bpy.data.node_groups.new('Swell', 'GeometryNodeTree')
    g.interface.new_socket('Geometry', in_out='INPUT', socket_type='NodeSocketGeometry')
    g.interface.new_socket('Geometry', in_out='OUTPUT', socket_type='NodeSocketGeometry')
    t = Tree(g)
    gi = t.node('NodeGroupInput')
    sec = t.node('GeometryNodeInputSceneTime').outputs['Seconds']
    p = t.node('GeometryNodeInputPosition').outputs[0]
    amp = t.node('GeometryNodeInputNamedAttribute', {'Name': 'amp'}, data_type='FLOAT').outputs[0]
    roll = t.v('ADD', p, t.v('SCALE', (0.6, -1.6, 0), scale=sec))
    a = t.m('SUBTRACT', t.noise(t.v('MULTIPLY', roll, (0.5, 1, 1)), 0.13, 1, w=t.m('MULTIPLY', sec, 0.25)), 0.5)
    b = t.m('SUBTRACT', t.noise(roll, 0.45, 3, 0.5, w=t.m('MULTIPLY', sec, 0.5)), 0.5)
    h = t.m('MULTIPLY', t.m('ADD', t.m('MULTIPLY', a, 2.6), t.m('MULTIPLY', b, 1.0)), amp)
    out = t.node('GeometryNodeSetPosition', {'Geometry': gi.outputs[0], 'Offset': t.xyz(0, 0, h)})
    t.node('NodeGroupOutput', {0: out.outputs[0]})
    ob.modifiers.new('Swell', 'NODES').node_group = g


def sea_material():
    def build(t):
        env = t.group('Env').outputs
        p = t.pos()
        dist = t.node('ShaderNodeLightPath').outputs['Ray Length']
        far = t.step(dist, 5, 150)
        calm = t.attr('amp')
        time = env['Time']
        q = t.v('MULTIPLY', p, (1.0, 1.5, 1.0))
        big = t.noise(q, 0.55, 3, 0.55, w=t.m('MULTIPLY', time, 0.55))
        small = t.noise(q, 2.3, 5, 0.6, w=t.m('MULTIPLY', time, 1.1))
        strength = t.m('MULTIPLY', t.m('SUBTRACT', 1.0, t.m('MULTIPLY', far, 0.72)), t.m('ADD', 0.07, t.m('MULTIPLY', calm, 0.5)))
        nor = t.bump(t.m('ADD', big, t.m('MULTIPLY', small, 0.35)), strength, 0.55)
        depth = t.attr('depth')
        deep = t.mix(t.step(depth, 0.0, 3.4), (0.07, 0.30, 0.28), (0.006, 0.030, 0.048))
        edge = t.m('ADD', t.attr('foam'), t.m('MULTIPLY', t.step(depth, 0.5, 0.0), 0.55))
        lace = t.noise(t.v('MULTIPLY', p, (1, 1, 0)), 1.4, 8, 0.72, w=t.m('MULTIPLY', time, 0.5), dist=1.2)
        foam = t.step(t.m('ADD', t.m('MULTIPLY', edge, 0.62), lace), 0.82, 1.0)
        foam = t.m('MULTIPLY', foam, t.step(edge, 0.02, 0.2))
        col = t.mix(foam, deep, (0.9, 0.92, 0.95))
        rough = t.m('ADD', t.m('ADD', 0.035, t.m('MULTIPLY', far, 0.10)), t.m('MULTIPLY', foam, 0.6))
        return t.principled(color=col, rough=rough, ior=1.333, normal=nor, spec=0.6)
    return material('Sea', build)


def rock_mesh(name, x, y, r, h, mat):
    n, m = 64, 40
    th, ph = np.meshgrid(np.linspace(0, 2 * np.pi, n, endpoint=False), np.linspace(0.02, np.pi * 0.62, m))
    d = np.stack([np.sin(ph) * np.cos(th), np.sin(ph) * np.sin(th), np.cos(ph)], -1)
    k = 1 + 0.95 * (fbm(d[..., 0] * 1.7 + x + d[..., 2], d[..., 1] * 1.7 + y - d[..., 2], 6, 0.58) - 0.5)
    lean = d[..., 2] * r * 0.35
    V = np.stack([x + d[..., 0] * r * k + lean * np.sin(x), y + d[..., 1] * r * k, d[..., 2] * h * k - 0.35], -1).reshape(-1, 3)
    F = [(i * n + j, (i + 1) * n + j, (i + 1) * n + (j + 1) % n, i * n + (j + 1) % n) for i in range(m - 1) for j in range(n)]
    return mesh_object(name, V, F, mat)


def wet_rock():
    def build(t):
        p = t.pos()
        z = t.sep(p)[2]
        c = t.noise(p, 1.6, 10, 0.7)
        col = t.mix(c, (0.03, 0.028, 0.032), (0.30, 0.25, 0.22))
        wet = t.step(t.m('ADD', z, c), 2.6, 0.9)
        return t.principled(color=t.mix(wet, col, (0.025, 0.026, 0.032)), rough=t.m('SUBTRACT', 0.75, t.m('MULTIPLY', wet, 0.55)),
                            normal=t.bump(c, 0.8, 0.5), spec=0.6)
    return material('WetRock', build)


def spray():
    """Droplets thrown up where the swell breaks on the rocks."""
    def build(t):
        return t.principled(color=(0.95, 0.97, 1.0), rough=0.25, emit=(1.0, 0.72, 0.48), power=0.35)
    drop = material('Drop', build)
    pts, vel, ph = [], [], []
    for x, y, r, h in ROCKS[:11]:
        n = int(1500 * r / 2)
        a = rng.uniform(0, 2 * np.pi, n)
        pts.append(np.stack([x + np.cos(a) * r * 0.95, y + np.sin(a) * r * 0.95, np.zeros(n)], -1))
        up = rng.gamma(3.0, 1.15, n)
        vel.append(np.stack([np.cos(a) * rng.uniform(0.1, 1.5, n), np.sin(a) * rng.uniform(0.1, 1.5, n), up], -1))
        burst = rng.choice([0.0, 0.5], n) + rng.normal(0, 0.055, n) + (x * 0.37) % 1
        ph.append(burst)
    return scatter('Spray', np.concatenate(pts), drop, size=rng.gamma(1.6, 0.0028, sum(map(len, pts))) + 0.002,
                   velocity=np.concatenate(vel), phase=np.concatenate(ph) % 1, period=1.7)


def build():
    xs = np.concatenate([np.linspace(-900, -60, 60)[:-1], np.linspace(-60, 60, 460), np.linspace(60, 900, 60)[1:]])
    ys = np.concatenate([np.linspace(-330, -224, 30)[:-1], np.linspace(-224, 70, 900), np.linspace(70, 1500, 50)[1:]])
    X, Y = np.meshgrid(xs, ys)
    depth = np.clip(-terrain.height(X, Y), -1, 8)
    depth = np.where((np.abs(X) > 212) | (Y < -144) | (Y > 260), 8, depth)
    amp = smooth(-62, -128, Y) * smooth(0, 2.0, depth) * 0.9 + 0.035
    foam = np.zeros_like(X)
    for x, y, r, h in ROCKS:
        d = np.hypot(X - x, Y - y) / r
        foam = np.maximum(foam, smooth(2.1, 0.95, d + 0.5 * (vnoise(X * 0.9, Y * 0.9) - 0.5)))
    ob = grid_object('Sea', X, Y, np.zeros_like(X), sea_material(), {'amp': amp, 'depth': depth, 'foam': foam})
    wave_nodes(ob)
    mat = wet_rock()
    for i, (x, y, r, h) in enumerate(ROCKS):
        rock_mesh(f'Rock{i}', x, y, r, h, mat)
    spray()
