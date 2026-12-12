"""The lamps: a low sun as key, coloured fills and rims, a strip of light that
sweeps the title, city glow, and the lemon that takes over from the sun."""
import bpy
import math
from mathutils import Vector
from common import HEX_LOCK, LAST, LINKS_A, LINKS_B, POWER_A, POWER_B, SUNSET_A, SUNSET_B, TITLE_IN, TITLE_UP, add, key
from network import HOME


def lamp(name, kind, loc, energy, color, size=1.0, size_y=None, target=None, energies=None, mirror=True, only=None):
    d = bpy.data.lights.new(name, kind)
    d.energy, d.color = energy, color
    if kind == 'AREA':
        d.size = size
        if size_y:
            d.shape, d.size_y = 'RECTANGLE', size_y
    elif kind != 'SUN':
        d.shadow_soft_size = size
    o = add(bpy.data.objects.new(name, d))
    o.location = loc
    if target:
        o.rotation_euler = (Vector(target) - Vector(loc)).to_track_quat('-Z', 'Y').to_euler()
    if energies:
        key(d, 'energy', energies)
    o.visible_glossy = mirror
    o.visible_camera = False
    if only:                                # this lamp reaches these objects and nothing else
        o.light_linking.receiver_collection = only
    return o


def build():
    # key: the sun, brought round to the left of the one we see so that it rakes the peaks
    az, el = math.radians(-52), math.radians(13)
    s = lamp('Sun', 'SUN', (0, 0, 200), 8.0, (1.0, 0.58, 0.30), energies={1: 8.0, SUNSET_A: 7.0, SUNSET_B - 10: 0.0})
    s.data.angle = math.radians(1.6)
    s.rotation_euler = Vector((-math.sin(az) * math.cos(el), -math.cos(az) * math.cos(el), -math.sin(el))).to_track_quat('-Z', 'Y').to_euler()
    s.visible_glossy = False
    # after sunset a cool moon from the right keeps the mountains drawn
    m = lamp('Moon', 'SUN', (0, 0, 200), 0.0, (0.45, 0.62, 1.0), energies={SUNSET_A: 0.0, SUNSET_B: 0.75})
    m.data.angle = math.radians(2)
    m.rotation_euler = Vector((-0.75, 0.35, -0.5)).to_track_quat('-Z', 'Y').to_euler()
    m.visible_glossy = False

    on = {1: 0.0, TITLE_IN - 6: 0.0}
    title = (0, 0, 4)
    cast = bpy.data.collections.new('TitleCast')
    for ob in bpy.data.objects:
        if ob.name.startswith('VisionWorld') or ob.name == 'TitleSpray':
            cast.objects.link(ob)
    mark = bpy.data.collections.new('MarkCast')
    for ob in bpy.data.objects['Mark'].children_recursive:
        mark.objects.link(ob)
    lamp('Front', 'AREA', (0, -60, 30), 0, (1.0, 0.90, 0.80), 70, 22, title, {**on, TITLE_UP: 26000, SUNSET_A: 26000, SUNSET_B: 18000}, only=cast)
    lamp('FillWarm', 'AREA', (-46, -62, 26), 0, (1.0, 0.70, 0.48), 22, 16, title, {**on, TITLE_UP: 30000, SUNSET_A: 30000, SUNSET_B: 12000}, only=cast)
    lamp('FillCyan', 'AREA', (48, -46, 14), 0, (0.25, 0.68, 1.0), 12, 20, title, {**on, TITLE_UP: 20000, SUNSET_A: 20000, SUNSET_B: 26000}, only=cast)
    lamp('RimMagenta', 'AREA', (-34, 34, 16), 0, (1.0, 0.22, 0.48), 14, 14, title, {**on, TITLE_UP: 16000, SUNSET_B: 30000}, only=cast)
    lamp('RimGold', 'AREA', (30, 30, 24), 0, (1.0, 0.62, 0.22), 14, 14, title, {**on, TITLE_UP: 26000, SUNSET_B: 22000}, only=cast)
    # the sweep: a tall bright strip passing in front of the letters
    sweep = lamp('Sweep', 'AREA', (-60, -30, 12), 0, (1.0, 0.95, 0.86), 2.6, 34, None, {TITLE_UP - 12: 0, TITLE_UP - 4: 34000, TITLE_UP + 34: 34000, TITLE_UP + 42: 0, 276: 0, 282: 15000, 326: 15000, 334: 0}, only=cast)
    sweep.rotation_euler = (math.radians(86), math.radians(16), 0)
    key(sweep, 'location', {TITLE_UP - 8: (-62, -30, 10), TITLE_UP + 38: (62, -30, 10), 274: (-62, -30, 10), 334: (62, -30, 10)}, 'LINEAR')

    # the way in: warm edges and a cool fill on the rocks
    stones = bpy.data.collections.new('RockCast')
    for ob in bpy.data.objects:
        if ob.name.startswith('Rock'):
            stones.objects.link(ob)
    lamp('RockEdge', 'AREA', (-34, -130, 22), 60000, (1.0, 0.55, 0.25), 20, 12, (0, -178, 2), only=stones)
    lamp('RockEdge2', 'AREA', (40, -140, 20), 45000, (1.0, 0.50, 0.30), 20, 12, (4, -178, 2), only=stones)
    lamp('RockFill', 'AREA', (6, -226, 16), 16000, (0.35, 0.55, 1.0), 24, 12, (0, -180, 2), only=stones)
    # colour in the streets and on the beach
    for i, (p, e, c, r) in enumerate((((-44, -40, 5), 2600, (1.0, 0.18, 0.5), 3), ((-40, 5, 4), 2600, (0.1, 0.75, 1.0), 3), ((-60, -70, 6), 2600, (1.0, 0.6, 0.15), 3),
                                      ((-58, 20, 8), 3200, (1.0, 0.55, 0.12), 4), ((58, 30, 5), 2400, (1.0, 0.25, 0.4), 3), ((66, 18, 6), 2400, (0.2, 0.8, 1.0), 3))):
        lamp(f'Street{i}', 'POINT', p, e, c, r, energies={1: e, SUNSET_A: e, SUNSET_B: e * 2.2}, mirror=False)
    # the giant, edged by the low sun and then by the lemon
    body = bpy.data.collections.new('GiantCast')
    body.objects.link(bpy.data.objects['GiantSkin'])
    lamp('GiantSun', 'AREA', (-120, 150, 70), 190000, (1.0, 0.50, 0.22), 30, 30, (-82, 82, 42), {1: 190000, SUNSET_A: 190000, SUNSET_B: 60000}, only=body)
    lamp('GiantLemon', 'AREA', (-34, 112, 56), 0, (1.0, 0.74, 0.22), 14, 26, (-70, 80, 40), {LINKS_A + 14: 0, HEX_LOCK: 14000, HEX_LOCK + 24: 12000}, only=body)
    # the lemon: rises behind the title and becomes the light of the world
    x, y, z = HOME
    g = lamp('LemonGlow', 'POINT', (x, y - 13, z + 1), 0, (1.0, 0.72, 0.16), 5, energies={LINKS_A: 0, LINKS_B: 7000, HEX_LOCK + 2: 30000, HEX_LOCK + 20: 14000}, mirror=False)
    g.parent, g.location = bpy.data.objects['Mark'], (0, -13, 0)
    rest = bpy.data.collections.new('NotTheMark')      # it lights the world, not the lemon's own face or the giant's
    for ob in (*mark.objects, bpy.data.objects['GiantSkin']):
        rest.objects.link(ob)
    g.light_linking.receiver_collection = rest
    for link in rest.collection_objects:
        link.light_linking.link_state = 'EXCLUDE'
    lamp('LemonBack', 'AREA', (4, 34, 34), 0, (1.0, 0.90, 0.55), 16, 16, HOME, {LINKS_A: 0, LINKS_B: 40000}, only=mark)
    lamp('LemonKey', 'AREA', (-20, -20, 44), 0, (1.0, 0.97, 0.90), 9, 9, HOME, {LINKS_A: 0, LINKS_B: 30000}, only=mark)
    lamp('LineGlow', 'AREA', (0, -32, 6), 0, (1.0, 0.78, 0.25), 26, 2, (0, -28, 0), {POWER_A + 8: 0, POWER_B: 1500}, mirror=False)
