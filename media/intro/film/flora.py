"""Pine forest on the foothills and palms along the beaches."""
import numpy as np
from common import mesh_object, rng, vnoise
from nodes import material
from scatter import instance
import terrain


def leaf_material(name, dark, light):
    def build(t):
        r = t.node('ShaderNodeObjectInfo').outputs['Random']
        return t.principled(color=t.mix(r, dark, light), rough=0.7, sss=0.15, sss_r=light, sss_s=0.1)
    return material(name, build)


def bark():
    return material('Bark', lambda t: t.principled(color=(0.16, 0.10, 0.06), rough=0.9))


def pine_source():
    V, F = [], []
    for k in range(6):
        z0, r, h = 0.25 + k * 0.34, 0.62 * (1 - k / 6.6), 0.62
        n, base = 11, len(V)
        for i in range(n):
            a = 2 * np.pi * i / n + k
            rr = r * (1.0 if i % 2 else 0.62)
            V.append((np.cos(a) * rr, np.sin(a) * rr, z0 - 0.06 * (i % 2)))
        V.append((0, 0, z0 + h))
        F += [(base + i, base + (i + 1) % n, base + n) for i in range(n)]
    return mesh_object('PineSource', V, F, leaf_material('Pine', (0.008, 0.028, 0.014), (0.035, 0.075, 0.025)), False)


def palm_source():
    V, F, mats = [], [], []
    n, m = 8, 14
    spine = [np.array([0.9 * (k / (m - 1)) ** 2, 0, 5.2 * k / (m - 1)]) for k in range(m)]
    for k, c in enumerate(spine):
        r = 0.17 * (1 - 0.55 * k / m) + (0.025 if k % 2 else 0)
        V += [(c[0] + np.cos(a) * r, c[1] + np.sin(a) * r, c[2]) for a in np.arange(n) * 2 * np.pi / n]
    for k in range(m - 1):
        F += [(k * n + i, k * n + (i + 1) % n, (k + 1) * n + (i + 1) % n, (k + 1) * n + i) for i in range(n)]
    mats += [0] * len(F)
    top = spine[-1]
    for k in range(17):
        yaw, lift, L = k * 2.4, 0.95 - 0.085 * k, 2.4 + 0.25 * np.sin(k * 3)
        d, side = np.array([np.cos(yaw), np.sin(yaw), 0]), np.array([-np.sin(yaw), np.cos(yaw), 0])
        rib = [top + d * L * u + np.array([0, 0, L * (lift * u - 1.15 * u * u)]) for u in np.linspace(0, 1, 12)]
        for i in range(11):                 # each frond is two rows of separate leaflets
            u = i / 11
            w = 0.62 * np.sin(np.pi * min(1, u * 0.9 + 0.12)) ** 0.7
            for sgn in (-1, 1):
                b = len(V)
                a0, a1 = rib[i], rib[i] * 0.45 + rib[i + 1] * 0.55
                tip = a1 + side * sgn * w + d * 0.28 - np.array([0, 0, 0.28 * w + 0.05])
                V += [a0, a1, tip]
                F.append((b, b + 1, b + 2)); mats.append(1)
    ob = mesh_object('PalmSource', V, F, bark(), False)
    ob.data.materials.append(leaf_material('Frond', (0.020, 0.060, 0.014), (0.09, 0.16, 0.03)))
    ob.data.polygons.foreach_set('material_index', mats)
    return ob


def build():
    n = 60000
    x, y = rng.uniform(-200, 200, n), rng.uniform(-140, 190, n)
    s, z = terrain.shore(x, y), terrain.height(x, y)
    e = 0.8
    slope = np.hypot(terrain.height(x + e, y) - z, terrain.height(x, y + e) - z) / e
    clump = vnoise(x * 0.06, y * 0.06) * 0.7 + vnoise(x * 0.2, y * 0.2) * 0.3
    ok = (s > 9) & (z > 2.2) & (z < 20) & (slope < 0.95) & (clump > 0.40 + 0.013 * z) & (terrain.city_mask(x, y) < 0.05)
    P = np.stack([x, y, z - 0.1], -1)[ok][:14000]
    instance('Pines', P, pine_source(), rng.uniform(0.7, 1.7, len(P)), rng.uniform(0, 6.28, len(P)))

    n = 9000
    x, y = rng.uniform(-110, 110, n), rng.uniform(-130, 60, n)
    s, z = terrain.shore(x, y), terrain.height(x, y)
    ok = (s > 2.4) & (s < 10) & (z < 2.4) & ((terrain.city_mask(x, y) < 0.2) | (s < 4.2))
    P = np.stack([x, y, z - 0.15], -1)[ok][:330]
    # a few placed by hand to frame the way in
    hand = np.array([[33.5, -104], [36, -99], [38.5, -107], [35, -90], [40, -95], [37, -82], [-35, -104], [-37, -110]])
    hz = terrain.height(hand[:, 0], hand[:, 1])
    P = np.concatenate([P, np.column_stack([hand, hz - 0.1])])
    instance('Palms', P, palm_source(), rng.uniform(0.75, 1.25, len(P)), rng.uniform(0, 6.28, len(P)))
    print('pines and palms', len(P))
