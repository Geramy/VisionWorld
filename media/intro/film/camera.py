"""One unbroken camera move, from the wave tops to the final tableau."""
import bpy
import math
import numpy as np
from mathutils import Matrix, Vector
from common import LAST, add
from paths import spline

# frame: position, look-at point, lens, focus distance, f-stop, roll in degrees
KEYS = [
    (1,   (1.5, -222, 1.55), (-1.5, -130, 5.0), 27, 26, 0.13, -1.5),
    (45,  (0.8, -186, 1.35), (-1.0, -90, 6.5), 27, 34, 0.14, 1.0),
    (85,  (-1.4, -152, 1.9), (0.5, -80, 7.5), 27, 24, 0.14, 2.5),
    (112, (-2.8, -130, 5.2), (-4.0, -40, 10.0), 27, 60, 0.14, -2.5),
    (145, (3.0, -108, 11.5), (-5.0, 0, 11.0), 28, 90, 0.16, -2.0),
    (190, (9.5, -86, 9.6), (-0.5, 0, 8.6), 31, 86, 0.22, 0.3),
    (240, (5.5, -77, 7.4), (0.0, 0, 10.6), 34, 72, 0.32, 0.4),
    (290, (1.3, -75.0, 6.6), (0.0, 0, 11.3), 34.5, 66, 0.36, 0.0),
    (LAST, (-1.2, -73.5, 6.2), (0.0, 0, 11.5), 35, 65, 0.36, 0.0),
]


def build():
    cd = bpy.data.cameras.new('Camera')
    cam = add(bpy.data.objects.new('Camera', cd))
    bpy.context.scene.camera = cam
    cd.clip_end = 5000
    cd.clip_start = 0.05
    cd.sensor_width = 36
    cd.dof.use_dof = True
    cd.dof.aperture_blades = 7
    f = spline([k[0] for k in KEYS], [(*k[1], *k[2], k[3], math.log(k[4]), k[5], k[6]) for k in KEYS])
    cam.rotation_mode = 'QUATERNION'
    ship = bpy.data.objects['Ship']
    last = None
    for fr in range(0, LAST + 2):
        v = f(fr)[0]
        # the wash of the ship rocks the camera as it goes by
        shake = math.exp(-((fr - 92) / 11.0) ** 2) * 0.035
        jit = [shake * (math.sin(fr * a) + 0.6 * math.sin(fr * b + 1)) for a, b in ((1.1, 2.3), (1.4, 2.7), (1.7, 0.9))]
        pos = Vector(v[:3]) + Vector(jit) * 0.5
        fwd = (Vector(v[3:6]) + Vector(jit) * 6 - pos).normalized()
        right = fwd.cross(Vector((0, 0, 1))).normalized()
        up = right.cross(fwd)
        r = math.radians(v[9])
        up, right = up * math.cos(r) + right * math.sin(r), right * math.cos(r) - up * math.sin(r)
        q = Matrix((right, up, -fwd)).transposed().to_quaternion()
        if last and q.dot(last) < 0:
            q.negate()
        last = q
        cam.location, cam.rotation_quaternion = pos, q
        cam.keyframe_insert('location', frame=fr)
        cam.keyframe_insert('rotation_quaternion', frame=fr)
        focus = math.exp(v[7])
        pull = math.exp(-max(0, abs(fr - 98) - 10) ** 2 / 90)
        if pull > 0.01:
            bpy.context.scene.frame_set(fr)
            focus = focus ** (1 - pull) * max(5.0, (ship.matrix_world.translation - pos).length) ** pull
        cd.lens, cd.dof.focus_distance, cd.dof.aperture_fstop = v[6], focus, v[8]
        cd.keyframe_insert('lens', frame=fr)
        cd.dof.keyframe_insert('focus_distance', frame=fr)
        cd.dof.keyframe_insert('aperture_fstop', frame=fr)
    return cam
