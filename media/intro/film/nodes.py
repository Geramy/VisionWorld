"""A terse way to write shader and geometry node trees."""
import bpy


class Tree:
    def __init__(self, tree, clear=True):
        self.t = tree
        if clear:
            tree.nodes.clear()

    def put(self, sock, v):
        if isinstance(v, bpy.types.NodeSocket):
            self.t.links.new(v, sock)
        elif v is not None:
            if sock.type == 'RGBA' and hasattr(v, '__len__') and len(v) == 3:
                v = (*v, 1.0)
            sock.default_value = v

    def node(self, kind, inputs=None, **props):
        n = self.t.nodes.new(kind)
        for k, v in props.items():
            setattr(n, k, v)
        for k, v in (inputs or {}).items():
            self.put(n.inputs[k], v)
        return n

    def m(self, op, a, b=None, c=None, clamp=False):
        n = self.node('ShaderNodeMath', operation=op, use_clamp=clamp)
        for i, v in enumerate((a, b, c)):
            if v is not None:
                self.put(n.inputs[i], v)
        return n.outputs[0]

    def v(self, op, a, b=None, c=None, scale=None):
        n = self.node('ShaderNodeVectorMath', operation=op)
        for i, v in enumerate((a, b, c)):
            if v is not None:
                self.put(n.inputs[i], v)
        if scale is not None:
            self.put(n.inputs['Scale'], scale)
        return n.outputs['Value'] if op in ('DOT_PRODUCT', 'LENGTH', 'DISTANCE') else n.outputs[0]

    def step(self, x, a, b, lo=0.0, hi=1.0):
        """Smoothstep from a to b, remapped to lo..hi."""
        n = self.node('ShaderNodeMapRange', interpolation_type='SMOOTHSTEP')
        for i, v in enumerate((x, a, b, lo, hi)):
            self.put(n.inputs[i], v)
        return n.outputs[0]

    def mix(self, f, a, b, blend='MIX'):
        n = self.node('ShaderNodeMix', data_type='RGBA', blend_type=blend)
        self.put(n.inputs[0], f)
        self.put(n.inputs[6], a)
        self.put(n.inputs[7], b)
        return n.outputs[2]

    def ramp(self, f, stops, ease='LINEAR'):
        n = self.node('ShaderNodeValToRGB')
        r = n.color_ramp
        r.interpolation = ease
        while len(r.elements) < len(stops):
            r.elements.new(0.5)
        for e, (p, c) in zip(r.elements, stops):
            e.position = p
            e.color = (*c, 1.0) if hasattr(c, '__len__') else (c, c, c, 1.0)
        self.put(n.inputs[0], f)
        return n.outputs[0]

    def noise(self, vec, scale, detail=4, rough=0.5, w=None, dist=0.0):
        n = self.node('ShaderNodeTexNoise', noise_dimensions='4D' if w is not None else '3D')
        for k, v in (('Vector', vec), ('Scale', scale), ('Detail', detail), ('Roughness', rough), ('Distortion', dist)):
            self.put(n.inputs[k], v)
        if w is not None:
            self.put(n.inputs['W'], w)
        return n.outputs[0]

    def sep(self, vec):
        return self.node('ShaderNodeSeparateXYZ', {0: vec}).outputs

    def xyz(self, x=0.0, y=0.0, z=0.0):
        return self.node('ShaderNodeCombineXYZ', {0: x, 1: y, 2: z}).outputs[0]

    def attr(self, name, color=False):
        n = self.node('ShaderNodeAttribute', attribute_name=name)
        return n.outputs['Color'] if color else n.outputs['Fac']

    def pos(self):
        return self.node('ShaderNodeNewGeometry').outputs['Position']

    def bump(self, height, strength, distance=1.0, normal=None):
        n = self.node('ShaderNodeBump', {'Height': height, 'Strength': strength, 'Distance': distance})
        if normal is not None:
            self.put(n.inputs['Normal'], normal)
        return n.outputs[0]

    def principled(self, **kw):
        n = self.node('ShaderNodeBsdfPrincipled')
        names = dict(color='Base Color', metal='Metallic', rough='Roughness', normal='Normal', emit='Emission Color',
                     power='Emission Strength', coat='Coat Weight', trans='Transmission Weight', ior='IOR',
                     sss='Subsurface Weight', sss_r='Subsurface Radius', sss_s='Subsurface Scale', alpha='Alpha',
                     spec='Specular IOR Level', coat_rough='Coat Roughness')
        for k, v in kw.items():
            self.put(n.inputs[names[k]], v)
        return n.outputs[0]

    def emission(self, color, strength):
        return self.node('ShaderNodeEmission', {0: color, 1: strength}).outputs[0]

    def mix_shader(self, f, a, b):
        return self.node('ShaderNodeMixShader', {0: f, 1: a, 2: b}).outputs[0]

    def hazed(self, shader):
        """The shader seen through the air of the scene. Wrap only the opaque
        part of a see-through material, or its clear parts would glow."""
        g = self.group('Haze')
        self.put(g.inputs[0], shader)
        return g.outputs[0]

    def group(self, name):
        n = self.node('ShaderNodeGroup')
        n.node_tree = bpy.data.node_groups[name]
        return n


def material(name, build, haze=True, lamp=False):
    """build(tree) returns the surface shader. haze wraps it in the air of the
    scene; lamp says whether its emission should light other things."""
    mat = bpy.data.materials.new(name)
    if not mat.node_tree:
        mat.use_nodes = True
    t = Tree(mat.node_tree)
    s = build(t)
    if haze:
        s = t.hazed(s)
    t.node('ShaderNodeOutputMaterial', {0: s})
    mat.cycles.emission_sampling = 'FRONT' if lamp else 'NONE'
    return mat
