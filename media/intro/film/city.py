"""Two districts on the shelves beside the lagoon. All towers are one mesh; the
windows are lit in the shader and come on as the sun goes down."""
import numpy as np
import bpy
from common import add, rng, smooth
from nodes import material
import terrain


class Batch:
    def __init__(self):
        self.v, self.f, self.uv, self.rnd, self.kind = [], [], [], [], []

    def prism(self, x, y, z0, z1, r0, r1, sides, rot, sx=1.0, sy=1.0, twist=0.0, levels=1, rnd=0.0, kind=0.0):
        base = len(self.v)
        per = 2 * r0 * np.sin(np.pi / sides) * (sx + sy) / 2
        for l in range(levels + 1):
            k = l / levels
            r = r0 + (r1 - r0) * k
            a = rot + twist * k + np.pi / sides + np.arange(sides) * 2 * np.pi / sides
            px, py = np.cos(a) * r * sx, np.sin(a) * r * sy
            c, s = np.cos(rot), np.sin(rot)
            for i in range(sides):
                self.v.append((x + px[i], y + py[i], z0 + (z1 - z0) * k))
        for l in range(levels):
            za, zb = z0 + (z1 - z0) * l / levels, z0 + (z1 - z0) * (l + 1) / levels
            for i in range(sides):
                j = (i + 1) % sides
                a, b = base + l * sides, base + (l + 1) * sides
                self.f.append((a + i, a + j, b + j, b + i))
                self.uv += [(i * per, za), ((i + 1) * per, za), ((i + 1) * per, zb), (i * per, zb)]
                self.rnd.append(rnd); self.kind.append(kind)
        top = base + levels * sides
        self.f.append(tuple(top + i for i in range(sides)))
        self.uv += [(0, -50)] * sides
        self.rnd.append(rnd); self.kind.append(2.0 if kind == 0 else kind)


def tower(b, x, y, z, h, w):
    r, rot, style = rng.random(), rng.choice([0, 0.12, -0.2, 0.4]), rng.random()
    if style < 0.40:            # stepped block
        zz, ww = z - 1, w
        for k in (0.62, 0.86, 1.0):
            b.prism(x, y, zz, z + h * k, ww, ww, 4, rot, rnd=r)
            b.prism(x, y, z + h * k, z + h * k + 0.12, ww * 1.03, ww * 1.03, 4, rot, rnd=r, kind=1.0)
            zz, ww = z + h * k, ww * 0.74
    elif style < 0.62:          # round
        b.prism(x, y, z - 1, z + h, w * 0.85, w * 0.8, 20, rot, rnd=r)
        b.prism(x, y, z + h, z + h + 0.25, w * 0.9, w * 0.9, 20, rot, rnd=r, kind=1.0)
        b.prism(x, y, z + h, z + h * 1.1, w * 0.45, w * 0.35, 20, rot, rnd=r)
    elif style < 0.80:          # twisted
        b.prism(x, y, z - 1, z + h * 1.12, w, w * 0.7, 4, rot, twist=1.1, levels=22, rnd=r)
        b.prism(x, y, z + h * 1.12, z + h * 1.12 + 0.2, w * 0.74, w * 0.74, 4, rot + 1.1, rnd=r, kind=1.0)
    else:                       # tapering spire
        b.prism(x, y, z - 1, z + h * 0.9, w, w * 0.45, 6, rot, levels=4, rnd=r)
        b.prism(x, y, z + h * 0.9, z + h * 1.35, w * 0.3, w * 0.02, 6, rot, rnd=r, kind=3.0)
    if h > 13:
        b.prism(x, y, z + h, z + h + 3.2, 0.06, 0.02, 5, 0, rnd=r, kind=3.0)
        b.prism(x, y, z + h + 3.2, z + h + 3.45, 0.13, 0.13, 6, 0, rnd=r, kind=4.0)


def facade():
    def build(t):
        env = t.group('Env').outputs
        uv = t.node('ShaderNodeTexCoord').outputs['UV']
        u, v = t.sep(uv)[:2]
        rnd, kind = t.attr('rnd'), t.attr('kind')
        cu, cv = t.m('DIVIDE', u, 0.46), t.m('DIVIDE', v, 0.50)
        cell = t.xyz(t.m('FLOOR', cu), t.m('FLOOR', cv), t.m('MULTIPLY', rnd, 913.0))
        wn = t.node('ShaderNodeTexWhiteNoise', {'Vector': cell}, noise_dimensions='3D').outputs
        a, b = t.m('FRACT', cu), t.m('FRACT', cv)
        pane = t.m('MULTIPLY', t.m('MULTIPLY', t.m('GREATER_THAN', a, 0.14), t.m('LESS_THAN', a, 0.86)),
                   t.m('MULTIPLY', t.m('GREATER_THAN', b, 0.22), t.m('LESS_THAN', b, 0.80)))
        pane = t.m('MULTIPLY', pane, t.m('LESS_THAN', kind, 0.5))
        share = t.step(env['Dusk'], 0.0, 1.0, 0.22, 0.50)
        on = t.m('MULTIPLY', pane, t.m('LESS_THAN', wn[0], share))
        tone = t.ramp(t.sep(wn[1])[0], [(0.0, (1.0, 0.42, 0.11)), (0.45, (1.0, 0.62, 0.28)), (0.72, (1.0, 0.82, 0.6)), (0.86, (0.35, 0.75, 1.0)), (1.0, (1.0, 0.72, 0.10))])
        power = t.m('MULTIPLY', t.m('MULTIPLY', on, t.m('ADD', 0.35, t.sep(wn[1])[1])), t.step(env['Dusk'], 0, 1, 3.2, 5.0))
        trim = t.m('COMPARE', kind, 1.0, 0.1)
        lamp = t.m('COMPARE', kind, 4.0, 0.1)
        neon = t.ramp(rnd, [(0.0, (1.0, 0.62, 0.04)), (0.45, (0.15, 0.85, 1.0)), (0.75, (1.0, 0.13, 0.35)), (1.0, (0.35, 1.0, 0.3))], 'CONSTANT')
        emit = t.mix(trim, tone, neon)
        emit = t.mix(lamp, emit, (1.0, 0.05, 0.02))
        power = t.m('ADD', power, t.m('ADD', t.m('MULTIPLY', trim, t.step(env['Dusk'], 0, 1, 4, 9)), t.m('MULTIPLY', lamp, 30.0)))
        wall = t.mix(rnd, (0.06, 0.065, 0.08), (0.20, 0.17, 0.15))
        col = t.mix(pane, wall, (0.03, 0.045, 0.06))
        return t.principled(color=col, metal=t.m('MULTIPLY', pane, 0.5), rough=t.m('SUBTRACT', 0.55, t.m('MULTIPLY', pane, 0.43)), emit=emit, power=power)
    return material('Facade', build)


def build():
    b = Batch()
    spots = []
    # near district, left of the channel; far district, right of the lagoon
    for cx, cy, wx, wy, n, hmax in ((-70, -14, 35, 65, 900, 27), (72, 34, 23, 25, 260, 22)):
        for _ in range(n):
            x, y = cx + rng.uniform(-wx, wx), cy + rng.uniform(-wy, wy)
            s = float(terrain.shore(np.array(x), np.array(y)))
            z = float(terrain.height(np.array(x), np.array(y)))
            if s < 4.5 or z > 4:
                continue
            w = rng.uniform(1.2, 2.5)
            if any((x - p) ** 2 + (y - q) ** 2 < (w + r + 0.9) ** 2 for p, q, r in spots):
                continue
            spots.append((x, y, w))
            core = np.exp(-(((x - cx) / wx * 1.15) ** 2 + ((y - cy - wy * 0.15) / wy * 1.2) ** 2) * 1.5)
            h = 2.5 + hmax * core * rng.uniform(0.35, 1.0) * float(smooth(3, 16, s))
            tower(b, x, y, z, h, w)
    me = bpy.data.meshes.new('City')
    me.from_pydata(b.v, [], b.f)
    me.uv_layers.new(name='UVMap').data.foreach_set('uv', np.asarray(b.uv, 'f').ravel())
    for k, a in (('rnd', b.rnd), ('kind', b.kind)):
        me.attributes.new(k, 'FLOAT', 'FACE').data.foreach_set('value', np.asarray(a, 'f'))
    me.materials.append(facade())
    add(bpy.data.objects.new('City', me))
    print('towers', len(spots))
