"""Islands that hang in the sky, with waterfalls running off their edges."""
import numpy as np
from common import LAST, fbm, key, mesh_object, ridged, rng, vnoise
from nodes import material
from scatter import instance
import bpy
import terrain

# x, y, z, radius, depth, waterfall angle (radians) or None
SKY = [(-122, 96, 58, 14, 20, -1.1), (72, 92, 46, 14, 21, -1.9), (34, -52, 25, 6, 8, -2.5), (-33, -88, 26, 7, 9, -1.0),
       (98, 10, 62, 9, 15, None), (-70, -30, 52, 8, 12, -0.6), (29, 100, 42, 9, 11, -1.4), (-27, 122, 50, 6, 7, None),
       (-18, -82, 12.5, 4, 5, -0.5), (19, -76, 9.5, 4.2, 5.5, -2.6)]


def top(a, r, seed):
    """Height of the upper side at angle a, r in 0..1."""
    x, y = np.cos(a) * r, np.sin(a) * r
    crag = ridged(x * 1.1 + seed, y * 1.1 + seed, 6) * np.exp(-((x - 0.25) ** 2 + (y - 0.3) ** 2) * 7)
    return 0.12 * (1 - r ** 2) + 0.25 * np.maximum(0, fbm(x * 2.1 + seed, y * 2.1, 5) - 0.45) * (1 - r ** 4) + 0.75 * crag * (1 - r ** 3)


def edge(a, seed):
    return 0.82 + 0.36 * fbm(np.cos(a) * 1.6 + seed * 3, np.sin(a) * 1.6, 4)


def island_material():
    def build(t):
        geo = t.node('ShaderNodeNewGeometry')
        p = geo.outputs['Position']
        up = t.sep(geo.outputs['Normal'])[2]
        c = t.noise(t.v('MULTIPLY', p, (1, 1, 0.45)), 0.55, 10, 0.68)
        f = t.noise(p, 2.2, 6, 0.6)
        rock = t.mix(c, (0.035, 0.03, 0.032), (0.30, 0.24, 0.20))
        grass = t.mix(f, (0.018, 0.055, 0.012), (0.12, 0.20, 0.05))
        col = t.mix(t.step(t.m('ADD', up, t.m('MULTIPLY', f, 0.2)), 0.45, 0.72), rock, grass)
        return t.principled(color=col, rough=0.9, normal=t.bump(c, 0.8, 1.2), spec=0.3)
    return material('SkyIsland', build)


def water_material():
    def build(t):
        env = t.group('Env').outputs
        u, v = t.sep(t.node('ShaderNodeTexCoord').outputs['UV'])[:2]
        p = t.xyz(t.m('MULTIPLY', u, 5.0), t.m('ADD', t.m('MULTIPLY', v, 2.2), t.m('MULTIPLY', env['Time'], 0.75)), 0)
        n = t.noise(p, 2.4, 6, 0.65)
        side = t.m('MULTIPLY', t.step(u, 0, 0.3), t.step(u, 1, 0.7))
        a = t.m('MULTIPLY', t.m('MULTIPLY', side, t.step(n, 0.36, 0.62)), t.step(v, 1.0, 0.93))
        glow = t.mix(env['Dusk'], (1.0, 0.72, 0.55), (0.2, 0.42, 0.75))
        body = t.principled(color=(0.85, 0.92, 1.0), rough=0.4, emit=glow, power=t.step(env['Dusk'], 0, 1, 0.35, 0.16))
        return t.mix_shader(a, t.node('ShaderNodeBsdfTransparent').outputs[0], t.hazed(body))
    return material('Waterfall', build, haze=False)


def mist_material():
    """Soft puffs, clear at their edges, where the falls land."""
    def build(t):
        env = t.group('Env').outputs
        face = t.m('SUBTRACT', 1.0, t.node('ShaderNodeLayerWeight', {'Blend': 0.5}).outputs['Facing'])
        n = t.noise(t.v('ADD', t.pos(), t.xyz(0, 0, t.m('MULTIPLY', env['Time'], -0.8))), 0.6, 4, 0.6)
        a = t.m('MULTIPLY', t.m('POWER', face, 4.5), t.m('MULTIPLY', t.step(n, 0.30, 0.75), 0.42))
        col = t.mix(env['Dusk'], (0.95, 0.66, 0.48), (0.10, 0.16, 0.27))
        return t.mix_shader(a, t.node('ShaderNodeBsdfTransparent').outputs[0], t.hazed(t.emission(col, 1.0)))
    return material('Mist', build, haze=False)


def puffs(i, x, y, w, mat):
    a, b = np.meshgrid(np.linspace(0, np.pi, 20), np.arange(32) * 2 * np.pi / 32, indexing='ij')
    ball = np.stack([np.sin(a) * np.cos(b), np.sin(a) * np.sin(b), np.cos(a)], -1).reshape(-1, 3)
    F = [(p * 32 + q, (p + 1) * 32 + q, (p + 1) * 32 + (q + 1) % 32, p * 32 + (q + 1) % 32) for p in range(19) for q in range(32)]
    g = max(0.0, float(terrain.height(np.array(x), np.array(y))))
    for k in range(5):
        s = w * rng.uniform(1.1, 2.2)
        o = mesh_object(f'Mist{i}_{k}', ball * (s, s, s * 0.75), F, mat)
        o.location = (x + rng.normal(0, w * 0.6), y + rng.normal(0, w * 0.6), g + s * 0.25)
        o.visible_shadow = False


def build_one(i, spec, mat, fall_mat, pine, mist):
    x, y, z, R, D, fall = spec
    seed = i * 7.7
    n = 120
    a = np.arange(n) * 2 * np.pi / n
    rows = []
    for r in np.linspace(0.02, 1, 26):
        k = edge(a, seed) * r
        rows.append(np.stack([np.cos(a) * R * k, np.sin(a) * R * k, top(a, r, seed) * R], -1))
    for q in np.linspace(0.03, 1, 60):      # hanging rock below: broken columns of different lengths
        r = (1 - q) ** 0.62
        x0, y0 = np.cos(a) * r, np.sin(a) * r
        spike = ridged(x0 * 1.25 + seed, y0 * 1.25 - seed, 6)
        hang = 0.12 * (1 - r ** 8) + (1 - r) ** 1.15 * (0.30 + 1.25 * spike)
        k = edge(a, seed) * (r + 0.07 * np.sin(np.pi * q) * (fbm(x0 * 5 + seed, y0 * 5, 4, 0.6) - 0.5))
        rows.append(np.stack([np.cos(a) * R * k, np.sin(a) * R * k, -D * hang], -1))
    V = np.concatenate(rows)
    m = len(rows)
    F = [(j * n + k, (j + 1) * n + k, (j + 1) * n + (k + 1) % n, j * n + (k + 1) % n) for j in range(m - 1) for k in range(n)]
    F += [tuple(range(n))]
    ob = mesh_object(f'SkyIsland{i}', V, F, mat)
    ob.location = (x, y, z)
    key(ob, 'location', {1: (x, y, z - 0.9), LAST // 2: (x, y, z + 0.9), LAST: (x, y, z - 0.4)})
    aa, rr = rng.uniform(0, 6.28, int(16 * R)), np.sqrt(rng.uniform(0, 0.9, int(16 * R)))
    ok = vnoise(np.cos(aa) * rr * 3 + seed, np.sin(aa) * rr * 3) > 0.52
    aa, rr = aa[ok], rr[ok]
    cnt = len(aa)
    k = edge(aa, seed) * rr
    P = np.stack([np.cos(aa) * R * k, np.sin(aa) * R * k, top(aa, rr, seed) * R - 0.1], -1)
    g = instance(f'SkyPines{i}', P, pine, rng.uniform(0.5, 1.15, cnt) * (0.5 + R / 24), rng.uniform(0, 6.28, cnt))
    g.parent = ob
    if fall is not None:
        w, steps = R * 0.17, 60
        e = float(edge(np.array([fall]), seed)[0]) * R
        d, s = np.array([np.cos(fall), np.sin(fall), 0]), np.array([-np.sin(fall), np.cos(fall), 0])
        V, F = [], []
        for j in range(steps):
            q = j / (steps - 1)
            c = d * (e * 0.93 + R * 0.28 * min(1, q * 5) ** 0.5) + np.array([0, 0, 0.1 - z * 1.02 * q ** 1.35])
            V += [c - s * w * (0.5 + 0.7 * q), c + s * w * (0.5 + 0.7 * q) + d * 0.2]
            if j:
                F.append((2 * j - 2, 2 * j - 1, 2 * j + 1, 2 * j))
        f = mesh_object(f'Fall{i}', V, F, fall_mat)
        uv = f.data.uv_layers.new(name='UVMap').data
        for li, loop in enumerate(f.data.loops):
            uv[li].uv = (loop.vertex_index % 2, (loop.vertex_index // 2) / (steps - 1))
        f.visible_shadow = False
        f.parent = ob
        puffs(i, *(np.array([x, y]) + d[:2] * (e * 0.93 + R * 0.28)), w, mist)


def build():
    mat, fall, mist = island_material(), water_material(), mist_material()
    pine = bpy.data.objects['PineSource']
    for i, spec in enumerate(SKY):
        build_one(i, spec, mat, fall, pine, mist)
