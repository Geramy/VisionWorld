"""Geometry-node scattering: copies of one object on points, or droplets that
fly on ballistic arcs."""
import bpy
import numpy as np
from common import add
from nodes import Tree


def points_object(name, pts, attrs):
    me = bpy.data.meshes.new(name)
    me.vertices.add(len(pts))
    me.vertices.foreach_set('co', np.asarray(pts, 'f').ravel())
    for k, a in attrs.items():
        a = np.asarray(a, 'f')
        kind = 'FLOAT_VECTOR' if a.ndim == 2 else 'FLOAT'
        me.attributes.new(k, kind, 'POINT').data.foreach_set('vector' if a.ndim == 2 else 'value', a.ravel())
    return add(bpy.data.objects.new(name, me))


def named(t, name, kind='FLOAT'):
    return t.node('GeometryNodeInputNamedAttribute', {'Name': name}, data_type=kind).outputs[0]


def begin(name):
    g = bpy.data.node_groups.new(name, 'GeometryNodeTree')
    g.interface.new_socket('Geometry', in_out='INPUT', socket_type='NodeSocketGeometry')
    g.interface.new_socket('Geometry', in_out='OUTPUT', socket_type='NodeSocketGeometry')
    t = Tree(g)
    return g, t, t.node('NodeGroupInput').outputs[0]


def instance(name, pts, source, size, spin):
    """Copies of `source` at pts, each with its own size and turn about z."""
    ob = points_object(name, pts, {'size': size, 'spin': spin})
    g, t, geo = begin(name)
    src = t.node('GeometryNodeObjectInfo', {'Object': source, 'As Instance': True})
    inst = t.node('GeometryNodeInstanceOnPoints', {'Points': geo, 'Instance': src.outputs['Geometry'],
                                                   'Rotation': t.xyz(0, 0, named(t, 'spin')), 'Scale': named(t, 'size')})
    t.node('NodeGroupOutput', {0: inst.outputs[0]})
    ob.modifiers.new('Copies', 'NODES').node_group = g
    source.hide_render = True
    source.location = (0, 0, 0)
    return ob


def scatter(name, pts, mat, size, velocity, phase, period=None, start=None, gravity=-5.2):
    """Droplets. With `period` they repeat for ever; with `start` (seconds, per
    point) each is thrown once."""
    ob = points_object(name, pts, {'size': size, 'vel': velocity, 'phase': phase if start is None else start})
    g, t, geo = begin(name)
    sec = t.node('GeometryNodeInputSceneTime').outputs['Seconds']
    if start is None:
        age = t.m('MULTIPLY', t.m('FRACT', t.m('ADD', t.m('DIVIDE', sec, period), named(t, 'phase'))), period)
    else:
        age = t.m('MAXIMUM', t.m('SUBTRACT', sec, named(t, 'phase')), 0.0)
    fall = t.m('MULTIPLY', t.m('MULTIPLY', age, age), gravity * 0.5)
    off = t.v('ADD', t.v('SCALE', named(t, 'vel', 'FLOAT_VECTOR'), scale=age), t.xyz(0, 0, fall))
    moved = t.node('GeometryNodeSetPosition', {'Geometry': geo, 'Offset': off}).outputs[0]
    z = t.sep(t.node('GeometryNodeInputPosition').outputs[0])[2]
    alive = t.m('MULTIPLY', t.m('GREATER_THAN', z, -0.3), t.m('GREATER_THAN', age, 0.001))
    now = t.v('ADD', named(t, 'vel', 'FLOAT_VECTOR'), t.xyz(0, 0, t.m('MULTIPLY', age, gravity)))
    long = t.m('ADD', 1.0, t.m('MULTIPLY', t.v('LENGTH', now), 0.55))
    turn = t.node('FunctionNodeAlignRotationToVector', {'Vector': now}, axis='Z').outputs[0]
    s = t.m('MULTIPLY', named(t, 'size'), alive)
    ball = t.node('GeometryNodeMeshIcoSphere', {'Radius': 1.0, 'Subdivisions': 2})
    inst = t.node('GeometryNodeInstanceOnPoints', {'Points': moved, 'Instance': ball.outputs[0], 'Rotation': turn,
                                                   'Scale': t.xyz(s, s, t.m('MULTIPLY', s, long))})
    t.node('NodeGroupOutput', {0: t.node('GeometryNodeSetMaterial', {'Geometry': inst.outputs[0], 'Material': mat}).outputs[0]})
    ob.modifiers.new('Fly', 'NODES').node_group = g
    return ob
