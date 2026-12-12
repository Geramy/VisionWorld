"""The spaceship that overtakes the camera, and a few more on the horizon."""
import bpy
import math
import numpy as np
from mathutils import Matrix, Vector
from common import LAST, empty, mesh_object
from nodes import material
from paths import spline

PATH = [(54, (17, -196, 16)), (68, (9.5, -167, 8.6)), (80, (5.2, -147, 5.4)), (92, (1.6, -127, 5.2)), (106, (-4.2, -105, 7.0)), (120, (-8.5, -76, 10.5)),
        (138, (-5, -26, 17)), (160, (12, 40, 30)), (190, (44, 130, 62)), (215, (90, 220, 96))]


def hull():
    def build(t):
        c = t.node('ShaderNodeTexCoord').outputs['Object']
        x, y, z = t.sep(c)[:3]
        br = t.node('ShaderNodeTexBrick', {'Vector': t.xyz(y, t.m('ADD', z, t.m('MULTIPLY', t.m('ABSOLUTE', x), 0.8)), 0), 'Scale': 2.1,
                                           'Mortar Size': 0.012, 'Color1': (0, 0, 0), 'Color2': (1, 1, 1)})
        seam, tone = br.outputs['Fac'], t.sep(br.outputs['Color'])[0]
        grime = t.noise(c, 1.7, 8, 0.7)
        col = t.mix(t.m('MULTIPLY', tone, 0.6), (0.50, 0.52, 0.55), (0.30, 0.32, 0.36))
        stripe = t.m('MULTIPLY', t.m('GREATER_THAN', t.m('ABSOLUTE', x), 1.55), t.m('LESS_THAN', t.m('ABSOLUTE', x), 2.0))
        col = t.mix(stripe, col, (0.95, 0.55, 0.02))
        col = t.mix(t.m('MULTIPLY', grime, 0.5), col, (0.10, 0.10, 0.11))
        col = t.mix(seam, col, (0.02, 0.02, 0.02))
        return t.principled(color=col, metal=0.85, rough=t.m('ADD', 0.2, t.m('MULTIPLY', grime, 0.25)), normal=t.bump(seam, -0.5, 0.05), coat=0.3)
    return material('Hull', build)


def glow(name, color, power):
    return material(name, lambda t: t.emission(color, power))


def plume_material():
    def build(t):
        v = t.sep(t.node('ShaderNodeTexCoord').outputs['UV'])[1]
        face = t.node('ShaderNodeLayerWeight', {'Blend': 0.35}).outputs['Facing']
        a = t.m('MULTIPLY', t.m('POWER', t.m('SUBTRACT', 1.0, v), 2.6), t.m('POWER', t.m('SUBTRACT', 1.0, face), 1.6))
        col = t.mix(t.m('POWER', t.m('SUBTRACT', 1.0, v), 3.0), (0.06, 0.35, 1.0), (0.55, 0.9, 1.0))
        return t.node('ShaderNodeAddShader', {0: t.node('ShaderNodeBsdfTransparent').outputs[0], 1: t.emission(col, t.m('MULTIPLY', a, 16.0))}).outputs[0]
    return material('Plume', build, haze=False)


def loft(name, rings, mat, n=40, power=2.6, offset=(0, 0, 0)):
    """rings: (y, half width, half height, z)."""
    ys = np.array([r[0] for r in rings], float)
    f = spline(ys, np.array([r[1:] for r in rings], float))
    q = np.linspace(ys[0], ys[-1], 60)
    w, h, z = np.maximum(f(q), [[0.01, 0.01, -9]]).T
    a = np.arange(n) * 2 * np.pi / n
    cx, cz = np.sign(np.cos(a)) * np.abs(np.cos(a)) ** (2 / power), np.sign(np.sin(a)) * np.abs(np.sin(a)) ** (2 / power)
    V = np.concatenate([np.stack([cx * w[i] + offset[0], np.full(n, q[i]) + offset[1], cz * h[i] + z[i] + offset[2]], -1) for i in range(60)])
    F = [(i * n + (k + 1) % n, i * n + k, (i + 1) * n + k, (i + 1) * n + (k + 1) % n) for i in range(59) for k in range(n)]
    F += [tuple(range(n)), tuple(59 * n + k for k in range(n))[::-1]]
    return mesh_object(name, V, F, mat)


def wing(name, side, pts, thick, mat):
    """A flat blade from its outline (x, y, z), bevelled."""
    V = [(side * x, y, z + thick * (1 - 0.75 * min(1, abs(x) / 5))) for x, y, z in pts] + [(side * x, y, z - thick * (1 - 0.75 * min(1, abs(x) / 5))) for x, y, z in pts]
    n = len(pts)
    F = [tuple(range(n)), tuple(range(n, 2 * n))[::-1]] + [(i, i + n, (i + 1) % n + n, (i + 1) % n) for i in range(n)]
    ob = mesh_object(name, V, F, mat, False)
    b = ob.modifiers.new('Bevel', 'BEVEL')
    b.width, b.segments = 0.05, 3
    return ob


def build_ship():
    root = empty('Ship')
    mat = hull()
    dark = material('ShipDark', lambda t: t.principled(color=(0.03, 0.03, 0.035), metal=0.9, rough=0.35))
    glass = material('Canopy', lambda t: t.principled(color=(0.02, 0.03, 0.04), metal=0.2, rough=0.04, coat=1.0, emit=(1.0, 0.6, 0.2), power=0.12))
    hotter = glow('EngineHeart', (0.55, 0.85, 1.0), 22.0)
    core, strip = glow('EngineCore', (0.10, 0.50, 1.0), 9.0), glow('ShipStrip', (1.0, 0.72, 0.1), 14.0)
    parts = [loft('Body', [(-4.2, .85, .62, .1), (-3, 1.15, .85, .12), (-.5, 1.2, .9, .1), (2, .82, .62, 0), (4, .42, .3, -.1), (5.4, .06, .05, -.16)], mat),
             loft('Cockpit', [(.2, .1, .1, .6), (.9, .5, .42, .62), (1.9, .46, .36, .5), (3.1, .08, .06, .24)], glass, 28, 2.1),
             loft('Keel', [(-4.0, .4, .3, -.7), (-2, .5, .4, -.72), (1, .32, .25, -.55), (2.4, .05, .05, -.4)], dark, 24)]
    pl = plume_material()
    for s in (-1, 1):
        parts.append(wing('Wing', s, [(.7, 1.6, 0), (1.9, .2, -.05), (4.9, -3.1, -.55), (5.1, -4.5, -.6), (4.2, -4.1, -.45), (2.2, -3.4, -.1), (.7, -3.5, 0)], .16, mat))
        fin = wing('Fin', s, [(0, 1.1, 0), (1.9, -.9, 0), (2.0, -1.7, 0), (0, -1.3, 0)], .08, mat)
        fin.location, fin.rotation_euler = (s * 1.5, -3.1, .55), (0, -s * 1.15, 0)
        parts.append(fin)
        for (ex, ez, er) in ((1.55, .12, .62), (.55, .28, .40)):
            off = (s * ex, 0, ez)
            parts.append(loft('Nacelle', [(-4.9, er * .82, er * .82, 0), (-4.4, er, er, 0), (-2.6, er * 1.05, er * 1.05, 0), (-1.2, er * .6, er * .6, 0), (-.7, er * .2, er * .2, 0)], mat, 32, 2.0, off))
            parts.append(loft('Ring', [(-5.1, er * .88, er * .88, 0), (-5.0, er * .95, er * .95, 0), (-4.75, er * .9, er * .9, 0)], dark, 32, 2.0, off))
            disc = [(off[0], -5.12, ez)] + [(off[0] + math.cos(a) * er * .78, -5.12, ez + math.sin(a) * er * .78) for a in np.arange(24) * math.pi / 12]
            parts.append(mesh_object('Core', disc, [(0, 1 + i, 1 + (i + 1) % 24) for i in range(24)], core))
            n, m, L = 24, 12, 5.5 * er / .62
            V = [(off[0] + math.cos(a) * er * .74 * (1 - .8 * k / (m - 1)), -5.1 - L * k / (m - 1), ez + math.sin(a) * er * .74 * (1 - .8 * k / (m - 1))) for k in range(m) for a in np.arange(n) * 2 * math.pi / n]
            hot = [(q[0] * 1.0 + (off[0] - q[0]) * .45, -5.16, ez + (q[2] - ez) * .55) for q in disc]
            parts.append(mesh_object('CoreHot', hot, [(0, 1 + i, 1 + (i + 1) % 24) for i in range(24)], hotter))
            p = mesh_object('Plume', V, [(k * n + i, k * n + (i + 1) % n, (k + 1) * n + (i + 1) % n, (k + 1) * n + i) for k in range(m - 1) for i in range(n)], pl)
            uv = p.data.uv_layers.new(name='UVMap').data
            for li, loop in enumerate(p.data.loops):
                uv[li].uv = (0, (loop.vertex_index // n) / (m - 1))
            p.visible_shadow = False
            parts.append(p)
        tip = loft('TipLight', [(-4.7, .05, .05, 0), (-4.4, .09, .09, 0), (-4.1, .05, .05, 0)], glow('Nav' + 'LR'[s > 0], (1, .05, .03) if s < 0 else (.1, 1, .25), 18), 10, 2, (s * 5.05, 0, -.6))
        bar = loft('Strip', [(-2.6, .02, .03, 0), (-1, .03, .04, 0), (1.4, .02, .03, 0)], strip, 8, 2, (s * 1.22, 0, .02))
        parts += [tip, bar]
    for p in parts:
        p.parent = root
    for x in (-1.5, 1.5):
        ld = bpy.data.lights.new('EngineLight', 'POINT')
        ld.energy, ld.color, ld.shadow_soft_size = 2600, (.35, .75, 1.0), .6
        o = bpy.data.objects.new('EngineLight', ld)
        bpy.context.scene.collection.objects.link(o)
        o.parent, o.location, o.visible_glossy = root, (x, -6.2, .1), False
    # lamps that travel with the ship and light only its hull
    cast = bpy.data.collections.new('ShipCast')
    for p in parts:
        cast.objects.link(p)
    for loc, e, c, size in (((-7, 1, 6), 900, (1.0, 0.72, 0.45), 4), ((6, -7, 5), 900, (1.0, 0.55, 0.30), 3), ((2, -9, -5), 500, (0.3, 0.6, 1.0), 5)):
        ld = bpy.data.lights.new('ShipLamp', 'AREA')
        ld.energy, ld.color, ld.size = e, c, size
        o = bpy.data.objects.new('ShipLamp', ld)
        bpy.context.scene.collection.objects.link(o)
        o.parent, o.location, o.visible_camera = root, loc, False
        o.rotation_euler = (-Vector(loc)).to_track_quat('-Z', 'Y').to_euler()
        o.light_linking.receiver_collection = cast
    return root


def fly(ob, path, scale=1.0, bank=9.0):
    f = spline([p[0] for p in path], [p[1] for p in path])
    fr = np.arange(path[0][0], path[-1][0] + 1)
    ob.rotation_mode = 'QUATERNION'
    ob.scale = (scale,) * 3
    last = None
    for k in fr:
        p, a, b = f(k)[0], f(k - 1)[0], f(k + 1)[0]
        turn = f(k + 4)[0] - 2 * p + f(k - 4)[0]
        fwd = Vector(b - a).normalized()
        right = fwd.cross(Vector((0, 0, 1))).normalized()
        roll = max(-1.0, min(1.0, float(Vector(turn).dot(right)) * bank * 0.1 + (0.35 if scale == 1.0 else 0) * math.exp(-((k - 90) / 18) ** 2)))
        up = (right.cross(fwd) + right * roll).normalized()
        q = Matrix((fwd.cross(up).normalized(), fwd, up)).transposed().to_quaternion()
        if last and q.dot(last) < 0:
            q.negate()
        last = q
        ob.location, ob.rotation_quaternion = p, q
        ob.keyframe_insert('location', frame=int(k))
        ob.keyframe_insert('rotation_quaternion', frame=int(k))


def build():
    root = build_ship()
    fly(root, PATH)
    for k, f in ((True, 1), (False, PATH[0][0]), (True, PATH[-1][0])):
        for o in root.children:
            o.hide_render = k
            o.keyframe_insert('hide_render', frame=f)
    parts = [o for o in root.children if o.type == 'MESH']
    for i, (path, s) in enumerate((([(1, (46, -60, 34)), (120, (30, 10, 40)), (LAST, (-34, 70, 62))], .55), ([(1, (-40, -20, 50)), (150, (-20, 30, 46)), (LAST, (40, 60, 40))], .42),
                                   ([(1, (60, 60, 40)), (200, (30, 70, 30)), (LAST, (-20, 60, 34))], .5))):
        r = empty(f'Far{i}')
        for p in parts:
            c = p.copy()
            c.animation_data_clear()
            c.hide_render = False
            bpy.context.scene.collection.objects.link(c)
            c.parent = r
        fly(r, path, s)
    return root
