"""Render settings and the lens: bloom, sun shafts, a little dispersion."""
import bpy
import math
import os
from bpy_extras.object_utils import world_to_camera_view
from mathutils import Vector
from common import FPS, LAST, ROOT, SUNSET_A, SUNSET_B, key
from env import SUN_AZ, SUN_DAY, SUN_DUSK, sun_dir


def use_metal():
    cp = bpy.context.preferences.addons['cycles'].preferences
    cp.compute_device_type = 'METAL'
    cp.refresh_devices()
    for d in cp.devices:
        d.use = d.type == 'METAL'


def settings(scale, samples, blur, out):
    s = bpy.context.scene
    r = s.render
    r.engine = 'CYCLES'
    use_metal()
    s.cycles.device = 'GPU'
    s.cycles.samples = samples
    s.cycles.use_adaptive_sampling = True
    s.cycles.adaptive_threshold = 0.015
    s.cycles.use_denoising = True
    s.cycles.denoiser = 'OPENIMAGEDENOISE'
    s.cycles.denoising_use_gpu = True
    s.cycles.max_bounces, s.cycles.diffuse_bounces, s.cycles.glossy_bounces = 5, 2, 3
    s.cycles.transmission_bounces, s.cycles.transparent_max_bounces = 3, 12
    s.cycles.sample_clamp_indirect, s.cycles.sample_clamp_direct = 6, 40
    s.cycles.caustics_reflective = s.cycles.caustics_refractive = False
    r.use_persistent_data = True
    r.resolution_x, r.resolution_y, r.resolution_percentage = 1920, 1080, scale
    r.fps, s.frame_start, s.frame_end = FPS, 1, LAST
    r.use_motion_blur, r.motion_blur_shutter = blur, 0.36
    r.image_settings.file_format, r.image_settings.color_mode = 'PNG', 'RGB'
    r.filepath = os.path.join(out, 'f_')
    r.use_file_extension, r.use_overwrite, r.use_placeholder = True, False, False
    r.use_stamp = False
    s.view_settings.view_transform = 'AgX'
    s.view_settings.look = 'AgX - Punchy'
    s.view_settings.exposure = 0.0


def lens():
    s = bpy.context.scene
    g = bpy.data.node_groups.new('Lens', 'CompositorNodeTree')
    g.interface.new_socket('Image', in_out='OUTPUT', socket_type='NodeSocketColor')
    n = g.nodes.new

    def glare(kind, src, **kw):
        e = n('CompositorNodeGlare')
        e.inputs['Type'].default_value = kind
        e.inputs['Quality'].default_value = 'High'
        e.inputs['Clamp'].default_value = True
        for k, v in kw.items():
            e.inputs[k.replace('_', ' ')].default_value = v
        g.links.new(src, e.inputs['Image'])
        return e
    rl = n('CompositorNodeRLayers')
    # only light near the sun may throw shafts, not engines or windows
    near = n('CompositorNodeEllipseMask')
    near.inputs['Size'].default_value = (0.16, 0.16)
    feather = n('CompositorNodeBlur')
    feather.inputs['Size'].default_value = (60, 60)
    g.links.new(near.outputs[0], feather.inputs[0])

    def blend(kind, a, b):
        m = n('ShaderNodeMix')
        m.data_type, m.blend_type = 'RGBA', kind
        m.inputs[0].default_value = 1.0
        g.links.new(a, m.inputs[6])
        g.links.new(b, m.inputs[7])
        return m.outputs[2]
    shafts = glare('Sun Beams', blend('MULTIPLY', rl.outputs['Image'], feather.outputs[0]), Threshold=25.0, Strength=0.5, Size=0.6, Maximum=8.0)
    bloom = glare('Bloom', blend('ADD', rl.outputs['Image'], shafts.outputs['Glare']), Threshold=1.0, Strength=0.42, Size=0.62, Maximum=14.0)
    streak = glare('Streaks', bloom.outputs[0], Threshold=9.0, Strength=0.05, Streaks=2, Fade=0.93, Maximum=20.0)
    streak.inputs['Streaks Angle'].default_value = 0.0
    grade = n('CompositorNodeHueSat')
    grade.inputs['Saturation'].default_value = 1.14
    g.links.new(streak.outputs[0], grade.inputs['Image'])
    disp = n('CompositorNodeLensdist')
    disp.inputs['Dispersion'].default_value = 0.005
    g.links.new(grade.outputs[0], disp.inputs['Image'])
    mask = n('CompositorNodeEllipseMask')
    mask.inputs['Size'].default_value = (1.12, 1.10)
    soft = n('CompositorNodeBlur')
    soft.inputs['Size'].default_value = (300, 300)
    g.links.new(mask.outputs[0], soft.inputs[0])
    vig = n('ShaderNodeMix')
    vig.data_type, vig.blend_type = 'RGBA', 'MULTIPLY'
    vig.inputs[0].default_value = 0.42
    g.links.new(disp.outputs[0], vig.inputs[6])
    g.links.new(soft.outputs[0], vig.inputs[7])
    g.links.new(vig.outputs[2], n('NodeGroupOutput').inputs[0])
    s.compositing_node_group = g
    # the shafts start at the sun, wherever it is in the picture
    for f in range(1, SUNSET_B + 1, 3):
        s.frame_set(f)
        k = min(1, max(0, (f - SUNSET_A) / (SUNSET_B - SUNSET_A)))
        v = world_to_camera_view(s, s.camera, s.camera.location + Vector(sun_dir(SUN_DAY + (SUN_DUSK - SUN_DAY) * k)) * 1000)
        shafts.inputs['Sun Position'].default_value = (v.x, v.y)
        shafts.inputs['Sun Position'].keyframe_insert('default_value', frame=f)
        near.inputs['Position'].default_value = (v.x, v.y)
        near.inputs['Position'].keyframe_insert('default_value', frame=f)
    key(shafts.inputs['Strength'], 'default_value', {1: 0.5, SUNSET_A + 10: 0.5, SUNSET_B - 20: 0.0})
