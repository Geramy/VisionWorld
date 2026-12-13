"""Bevelled metal letters that rise out of the lagoon, and the closing line."""
import bpy
import numpy as np
from mathutils import Matrix
from common import FONT, FPS, LAST, LEMON, POWER_A, POWER_B, SUNSET_A, SUNSET_B, TITLE_IN, TITLE_UP, add, key, rng
from nodes import material
from scatter import scatter


def solid_text(name, body, cap, extrude, bevel, mat, spacing=1.0, width=None):
    """Extruded, bevelled text as a mesh standing on z = 0 and facing -y."""
    cu = bpy.data.curves.new(name, 'FONT')
    cu.body = body
    cu.font = bpy.data.fonts.get('Manrope ExtraBold') or bpy.data.fonts.load(FONT, check_existing=True)
    cu.size, cu.align_x = 1.0, 'CENTER'
    cu.space_character = spacing
    k = cap / 0.72
    cu.extrude, cu.bevel_depth, cu.bevel_resolution, cu.resolution_u = extrude / k, bevel / k, 5, 14
    cu.offset = -bevel / k * 0.55
    ob = add(bpy.data.objects.new(name, cu))
    bpy.context.view_layer.update()
    me = bpy.data.meshes.new_from_object(ob.evaluated_get(bpy.context.evaluated_depsgraph_get()))
    bpy.data.objects.remove(ob)
    xs = [v.co.x for v in me.vertices]
    if width:
        k = width / (max(xs) - min(xs))
    mid = (max(xs) + min(xs)) / 2
    me.transform(Matrix.Rotation(np.pi / 2, 4, 'X') @ Matrix.Scale(k, 4) @ Matrix.Translation((-mid, 0, 0)))
    me.materials.clear()
    me.materials.append(mat)
    out = add(bpy.data.objects.new(name, me))
    bpy.context.view_layer.objects.active = out
    for o in bpy.context.selected_objects:
        o.select_set(False)
    out.select_set(True)
    bpy.ops.object.shade_auto_smooth(angle=0.6)
    return out


def split_letters(ob):
    """One object per letter; the dot of an i stays with its stem."""
    bpy.ops.object.mode_set(mode='EDIT')
    bpy.ops.mesh.select_all(action='SELECT')
    bpy.ops.mesh.remove_doubles(threshold=0.0005)
    bpy.ops.mesh.separate(type='LOOSE')
    bpy.ops.object.mode_set(mode='OBJECT')
    parts = []
    for p in bpy.context.selected_objects:
        xs = [v.co.x for v in p.data.vertices]
        parts.append([min(xs), max(xs), p])
    parts.sort(key=lambda q: q[0])
    letters = []
    for a, b, p in parts:
        if letters and min(b, letters[-1][1]) - max(a, letters[-1][0]) > 0.5 * min(b - a, letters[-1][1] - letters[-1][0]):
            letters[-1][2].append(p)
            letters[-1][1] = max(b, letters[-1][1])
        else:
            letters.append([a, b, [p]])
    return letters


def title_metal():
    def build(t):
        geo = t.node('ShaderNodeNewGeometry')
        p = geo.outputs['Position']
        face = t.m('ABSOLUTE', t.sep(geo.outputs['Normal'])[1])
        brushed = t.noise(t.v('MULTIPLY', p, (0.5, 6, 14)), 2.2, 4, 0.6)
        flat = t.step(face, 0.93, 0.995)
        rough = t.m('ADD', 0.10, t.m('MULTIPLY', flat, t.m('ADD', 0.10, t.m('MULTIPLY', brushed, 0.16))))
        col = t.mix(flat, (1.0, 0.80, 0.52), (0.97, 0.95, 0.93))
        z = t.sep(p)[2]
        wet = t.step(z, 1.6, 0.0)
        return t.principled(color=t.mix(t.m('MULTIPLY', wet, 0.4), col, (0.35, 0.38, 0.42)), metal=t.m('SUBTRACT', 1.0, t.m('MULTIPLY', flat, 0.5)), rough=rough, coat=0.5, coat_rough=0.05)
    return material('TitleMetal', build)


def vision_world():
    ob = solid_text('VisionWorld', 'Nexus Vision World', 7.6, 1.15, 0.22, title_metal(), 1.03, width=61)
    letters = split_letters(ob)
    apart = 2.3 * 11 / len(letters)         # however long the name, it takes the same time
    pts, vel, start = [], [], []
    for i, (a, b, parts) in enumerate(letters):
        f0 = TITLE_IN + i * apart
        f1 = TITLE_UP - 18 + i * apart
        for p in parts:
            key(p, 'location', {1: (0, 0, -11.5), f0: (0, 0, -11.5), f1: (0, 0, 1.15), f1 + 13: (0, 0, 0.62), LAST: (0, 0, 0.62)})
        n = 480                             # water thrown up as each letter breaks the surface
        x = rng.uniform(a, b, n)
        pts.append(np.stack([x, rng.choice([-1.4, 1.4], n) + rng.normal(0, 0.3, n), np.zeros(n)], -1))
        vel.append(np.stack([rng.normal(0, 1.0, n), rng.normal(0, 1.6, n) - 0.4, rng.gamma(4, 1.35, n)], -1))
        start.append((f0 + 4 + rng.uniform(0, 22, n)) / FPS)
    drop = bpy.data.materials['Drop']
    m = sum(map(len, pts))
    scatter('TitleSpray', np.concatenate(pts), drop, rng.gamma(1.6, 0.0085, m) + 0.006, np.concatenate(vel), None, start=np.concatenate(start), gravity=-13.0)
    print('letters', len(letters))


def closing_line():
    """Lemon metal that lights up from left to right like a current."""
    def build(t):
        geo = t.node('ShaderNodeNewGeometry')
        p = geo.outputs['Position']
        face = t.m('ABSOLUTE', t.sep(geo.outputs['Normal'])[1])
        front = t.node('ShaderNodeValue')
        key(front.outputs[0], 'default_value', {POWER_A + 8: -17.0, POWER_B: 17.0}, 'LINEAR')
        d = t.m('SUBTRACT', front.outputs[0], t.sep(p)[0])
        on = t.step(d, 0.0, 1.6)
        spark = t.m('MULTIPLY', t.step(d, -0.4, 0.4), t.step(d, 3.2, 0.6))
        power = t.m('MULTIPLY', t.step(face, 0.80, 0.98), t.m('ADD', t.m('MULTIPLY', on, 3.3), t.m('MULTIPLY', spark, 9.0)))
        return t.principled(color=(1.0, 0.80, 0.30), metal=1.0, rough=0.2, emit=(1.0, 0.70, 0.045), power=power)
    mat = material('LemonMetal', build, haze=False, lamp=True)
    ob = solid_text('PoweredBy', 'Powered by Lemonade Nexus', 1.6, 0.26, 0.05, mat, 1.05, width=26.5)
    key(ob, 'location', {1: (0, -33, -3.2), POWER_A - 8: (0, -33, -3.2), POWER_A + 13: (0, -33, 0.75), POWER_A + 20: (0, -33, 0.60)})


def build():
    vision_world()
    closing_line()
