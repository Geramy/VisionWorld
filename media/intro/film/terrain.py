"""The island: a crescent of beach, city shelf and snowy peaks round a lagoon
that opens to the south. `height(x, y)` is the single source for the ground."""
import numpy as np
from common import fbm, grid_object, ridged, smooth, vnoise
from nodes import material

# x, y, height, radius
PEAKS = [(-52, 132, 74, 66), (60, 138, 84, 72), (-112, 104, 54, 58), (122, 100, 56, 62), (-100, 168, 60, 62),
         (112, 176, 70, 70), (-22, 196, 36, 46), (26, 200, 40, 46), (160, 60, 34, 46), (-158, 70, 36, 46),
         (86, 92, 34, 34), (-80, 98, 30, 30)]


def shore(x, y):
    """Distance inland from the nearest water, in units (negative is water)."""
    wob = (fbm(x * 0.035, y * 0.035, 4) - 0.5) * 22
    lagoon = (np.sqrt((x / 41.0) ** 2 + ((y - 6) / 48.0) ** 2) - 1) * 42
    channel = np.where(y < 8, np.abs(x + 1) - 31 - 0.12 * np.maximum(0, -y - 30), 1e3)
    inner = np.minimum(lagoon, channel)
    outer = 185 - np.sqrt((x * 0.95) ** 2 + ((y - 58) * 1.0) ** 2)
    return np.minimum(inner + wob * 0.45, outer + wob * 1.6)


def city_mask(x, y):
    """1 on the two flat shelves the city stands on."""
    a = smooth(6, 0, np.maximum(np.abs(x + 70) - 36, np.abs(y + 14) - 66))
    b = smooth(6, 0, np.maximum(np.abs(x - 72) - 24, np.abs(y - 34) - 26))
    return np.maximum(a, b)


def height(x, y):
    s = shore(x, y)
    beach = np.where(s < 0, s * 0.16, 0.9 * (1 - np.exp(-np.maximum(s, 0) / 7.0)) + np.maximum(s - 6, 0) * 0.03)
    beach = np.maximum(beach, -5)
    inland = smooth(8, 46, s)
    hills = inland * (3 + 13 * fbm(x * 0.028 + 4, y * 0.028, 5)) * (0.55 + 0.45 * smooth(-60, 60, y))
    wx = x + 16 * (fbm(x * 0.03, y * 0.03 + 50, 4) - 0.5)
    wy = y + 16 * (fbm(x * 0.03 + 80, y * 0.03, 4) - 0.5)
    rock = ridged(wx * 0.021 + 3, wy * 0.021, 8)
    peaks = np.zeros_like(s)
    for px, py, h, r in PEAKS:
        d = np.sqrt((wx - px) ** 2 + (wy - py) ** 2) / r
        cone = np.clip(1 - d, 0, 1) ** 1.35 * h
        peaks = np.maximum(peaks, cone * (0.66 + 0.62 * rock))
    peaks = peaks * smooth(2, 34, s)
    natural = beach + np.maximum(hills, peaks) + 0.35 * np.minimum(hills, peaks) + 1.2 * inland * (vnoise(x * 0.4, y * 0.4) - 0.5)
    flat = np.where(s > 0, np.minimum(1.5, 0.2 + s * 0.4), beach)
    c = city_mask(x, y) * smooth(1, 4, s)
    return natural * (1 - c) + flat * c


def ground_material():
    def build(t):
        geo = t.node('ShaderNodeNewGeometry')
        p = geo.outputs['Position']
        z = t.sep(p)[2]
        up = t.sep(geo.outputs['Normal'])[2]
        big = t.noise(p, 0.11, 6, 0.6)
        fine = t.noise(p, 1.1, 8, 0.65)
        crag = t.noise(t.v('MULTIPLY', p, (1, 1, 2.6)), 0.38, 10, 0.68)
        sand = t.mix(fine, (0.55, 0.40, 0.25), (0.80, 0.64, 0.44))
        grass = t.mix(t.m('MULTIPLY', t.m('ADD', fine, big), 0.5), (0.020, 0.060, 0.016), (0.10, 0.17, 0.045))
        rock = t.mix(crag, (0.045, 0.043, 0.05), (0.24, 0.22, 0.21))
        snow = (0.86, 0.90, 0.96)
        zn = t.m('ADD', z, t.m('MULTIPLY', t.m('SUBTRACT', big, 0.5), 9.0))
        col = t.mix(t.step(t.m('ADD', z, fine), 1.5, 2.6), sand, grass)
        col = t.mix(t.step(t.m('ADD', up, t.m('MULTIPLY', t.m('SUBTRACT', fine, 0.5), 0.35)), 0.74, 0.58), col, rock)
        col = t.mix(t.step(zn, 17, 25), col, rock)
        ledge = t.step(t.m('ADD', up, t.m('MULTIPLY', t.m('SUBTRACT', crag, 0.5), 0.6)), 0.42, 0.62)
        white = t.m('MULTIPLY', t.step(zn, 21, 32), ledge)
        col = t.mix(white, col, snow)
        # paved, dark and slightly wet where the city stands
        paved = t.attr('city')
        col = t.mix(paved, col, (0.035, 0.038, 0.045))
        wet = t.step(z, 0.45, 0.1)
        rough = t.m('SUBTRACT', t.m('SUBTRACT', 0.92, t.m('MULTIPLY', wet, 0.55)), t.m('MULTIPLY', paved, 0.55))
        col = t.mix(t.m('MULTIPLY', wet, 0.5), col, (0.16, 0.12, 0.08))
        nor = t.bump(t.m('ADD', crag, t.m('MULTIPLY', fine, 0.3)), t.m('SUBTRACT', 0.75, t.m('MULTIPLY', t.m('MAXIMUM', white, paved), 0.6)), 1.6)
        return t.principled(color=col, rough=rough, normal=nor, spec=0.35)
    return material('Ground', build)


def build():
    xs, ys = np.linspace(-215, 215, 860), np.linspace(-145, 262, 815)
    X, Y = np.meshgrid(xs, ys)
    Z = height(X, Y)
    c = city_mask(X, Y) * smooth(2, 6, shore(X, Y)) * smooth(8, 4, Z)
    return grid_object('Island', X, Y, Z, ground_material(), {'city': c})
