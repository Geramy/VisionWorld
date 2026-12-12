"""Sky, sun and air. One 'Env' node group carries the time of day, so the sky,
the haze, the sea and the city windows all change together."""
import bpy
import math
from common import LAST, SUNSET_A, SUNSET_B, key
from nodes import Tree

SUN_AZ = math.radians(-3.0)     # the visible sun sits in the valley, just left of centre
SUN_DAY, SUN_DUSK = math.radians(6.2), math.radians(-3.5)


def sun_dir(elev, az=SUN_AZ):
    return (math.sin(az) * math.cos(elev), math.cos(az) * math.cos(elev), math.sin(elev))


def build_params():
    g = bpy.data.node_groups.new('Env', 'ShaderNodeTree')
    for name, kind in (('Dusk', 'NodeSocketFloat'), ('Sun', 'NodeSocketVector'), ('Time', 'NodeSocketFloat')):
        g.interface.new_socket(name, in_out='OUTPUT', socket_type=kind)
    t = Tree(g)
    dusk = t.node('ShaderNodeValue')
    key(dusk.outputs[0], 'default_value', {1: 0.0, SUNSET_A: 0.0, SUNSET_B: 1.0})
    time = t.node('ShaderNodeValue')
    key(time.outputs[0], 'default_value', {1: 0.0, LAST: LAST / 30.0}, 'LINEAR')
    elev = t.node('ShaderNodeValue')
    key(elev.outputs[0], 'default_value', {1: SUN_DAY, 150: SUN_DAY * 0.93, SUNSET_B: SUN_DUSK}, 'BEZIER')
    flat = t.m('COSINE', elev.outputs[0])
    sun = t.xyz(t.m('MULTIPLY', flat, math.sin(SUN_AZ)), t.m('MULTIPLY', flat, math.cos(SUN_AZ)), t.m('SINE', elev.outputs[0]))
    t.node('NodeGroupOutput', {0: dusk.outputs[0], 1: sun, 2: time.outputs[0]})


def build_haze():
    """Height fog solved along the ray: thick over the water, thin at the summits,
    warm towards the sun. It needs no samples, so it adds no noise."""
    g = bpy.data.node_groups.new('Haze', 'ShaderNodeTree')
    g.interface.new_socket('Shader', in_out='INPUT', socket_type='NodeSocketShader')
    g.interface.new_socket('Shader', in_out='OUTPUT', socket_type='NodeSocketShader')
    t = Tree(g)
    gi = t.node('NodeGroupInput')
    env = t.group('Env').outputs
    geo = t.node('ShaderNodeNewGeometry')
    lp = t.node('ShaderNodeLightPath')
    z = t.m('MAXIMUM', t.sep(geo.outputs['Position'])[2], 0.0)
    thin = t.m('EXPONENT', t.m('DIVIDE', z, -46.0))
    patch = t.noise(t.v('MULTIPLY', geo.outputs['Position'], (0.02, 0.02, 0.05)), 1.0, 2, w=t.m('MULTIPLY', env['Time'], 0.04))
    dens = t.m('MULTIPLY', t.m('ADD', 0.45, t.m('MULTIPLY', patch, 1.1)), t.step(env['Dusk'], 0, 1, 0.0027, 0.0019))
    depth = t.m('MULTIPLY', t.m('MULTIPLY', t.m('SUBTRACT', lp.outputs['Ray Length'], 14.0), dens), thin)
    fac = t.m('SUBTRACT', 1.0, t.m('EXPONENT', t.m('MULTIPLY', t.m('MAXIMUM', depth, 0.0), -1.0)))
    seen = t.m('MAXIMUM', lp.outputs['Is Camera Ray'], lp.outputs['Is Glossy Ray'])
    view = t.v('SCALE', geo.outputs['Incoming'], scale=-1.0)
    s = t.m('MAXIMUM', t.v('DOT_PRODUCT', view, env['Sun']), 0.0)
    day = t.mix(t.m('POWER', s, 13.0), (0.27, 0.31, 0.50), (1.40, 0.56, 0.17))
    day = t.mix(t.m('MULTIPLY', t.m('POWER', s, 90.0), 0.7), day, (2.6, 1.45, 0.65))
    night = t.mix(t.m('POWER', s, 5.0), (0.020, 0.034, 0.085), (0.16, 0.075, 0.115))
    col = t.mix(env['Dusk'], day, night)
    t.node('NodeGroupOutput', {0: t.mix_shader(t.m('MULTIPLY', fac, seen), gi.outputs[0], t.emission(col, 1.0))})


def build_world():
    w = bpy.data.worlds.new('Sky')
    bpy.context.scene.world = w
    t = Tree(w.node_tree)
    env = t.group('Env').outputs
    d = t.v('NORMALIZE', t.node('ShaderNodeTexCoord').outputs['Generated'])
    x, y, zz = t.sep(d)[:3]
    z = t.m('ABSOLUTE', zz)
    s = t.m('MAXIMUM', t.v('DOT_PRODUCT', d, env['Sun']), 0.0)
    day = t.ramp(z, [(0.0, (0.66, 0.38, 0.33)), (0.06, (0.52, 0.36, 0.42)), (0.17, (0.19, 0.27, 0.48)), (0.4, (0.05, 0.13, 0.36)), (1.0, (0.018, 0.055, 0.2))])
    day = t.mix(t.m('POWER', s, 18.0), day, (1.45, 0.56, 0.17))
    night = t.ramp(z, [(0.0, (0.10, 0.065, 0.12)), (0.08, (0.055, 0.052, 0.13)), (0.3, (0.014, 0.024, 0.075)), (1.0, (0.004, 0.008, 0.03))])
    night = t.mix(t.m('MULTIPLY', t.m('POWER', s, 12.0), t.step(z, 0.0, 0.3, 1.0, 0.0)), night, (0.62, 0.20, 0.13))
    # clouds: long streaks projected on a high plane, lit from below by the sun
    inv = t.m('DIVIDE', 1.0, t.m('ADD', z, 0.11))
    p = t.xyz(t.m('MULTIPLY', t.m('MULTIPLY', x, inv), 0.55), t.m('ADD', t.m('MULTIPLY', t.m('MULTIPLY', y, inv), 1.15), t.m('MULTIPLY', env['Time'], 0.02)), 0.0)
    n = t.noise(p, 1.3, 9, 0.6, w=t.m('MULTIPLY', env['Time'], 0.015), dist=0.35)
    cover = t.m('MULTIPLY', t.step(n, 0.47, 0.72), t.step(z, 0.015, 0.14))
    lit_day = t.mix(t.m('POWER', s, 9.0), (0.95, 0.50, 0.46), (3.2, 1.45, 0.58))
    lit_night = t.mix(t.m('POWER', s, 6.0), (0.030, 0.028, 0.062), (0.55, 0.13, 0.12))
    sky_day, sky_night = t.mix(t.m('MULTIPLY', cover, 0.85), day, lit_day), t.mix(t.m('MULTIPLY', cover, 0.6), night, lit_night)
    # the sun and its glow
    glow = t.m('ADD', t.m('MULTIPLY', t.m('POWER', s, 500.0), 5.0), t.m('MULTIPLY', t.m('POWER', s, 60.0), 0.75))
    disc = t.m('MULTIPLY', t.step(s, 0.99965, 0.99985), 60.0)
    above = t.step(zz, -0.02, 0.015)
    sun = t.v('SCALE', (1.0, 0.55, 0.22), scale=t.m('MULTIPLY', t.m('MULTIPLY', t.m('ADD', glow, disc), above), t.step(env['Dusk'], 0.3, 1.0, 1.0, 0.0)))
    sky = t.v('ADD', t.mix(env['Dusk'], sky_day, sky_night), sun)
    # stars
    vor = t.node('ShaderNodeTexVoronoi', {'Vector': d, 'Scale': 95.0})
    star = t.m('MULTIPLY', t.step(vor.outputs['Distance'], 0.02, 0.085, 1.0, 0.0), t.m('POWER', t.sep(vor.outputs['Color'])[0], 5.0))
    star = t.m('MULTIPLY', t.m('MULTIPLY', star, t.step(z, 0.05, 0.35)), t.m('MULTIPLY', t.step(env['Dusk'], 0.45, 1.0), t.m('SUBTRACT', 1.0, cover)))
    sky = t.v('ADD', sky, t.v('SCALE', (0.8, 0.9, 1.0), scale=t.m('MULTIPLY', star, 9.0)))
    t.node('ShaderNodeOutputWorld', {0: t.node('ShaderNodeBackground', {0: sky, 1: 1.0}).outputs[0]})
    w.cycles.sampling_method = 'MANUAL'
    w.cycles.sample_map_resolution = 512


def build():
    build_params()
    build_haze()
    build_world()
