"""Draws the planet of the icon in a wide sky, for the product page in the App Store.

  Blender --background --factory-startup --python tools/icon/draw_banner.py -- <folder> <kind> [samples] [percent]

Kinds and places are Apple's, from "Creative assets specifications". What matters has to stay
inside the safe area, as each device cuts the picture in its own way.
"""
import math
import pathlib
import sys
import tempfile
from dataclasses import dataclass

import bpy
import numpy as np
from mathutils import Vector

sys.path.insert(0, str(pathlib.Path(__file__).resolve().parent))
import draw_icon  # noqa: E402
import pictures  # noqa: E402
import planet  # noqa: E402


@dataclass
class Banner:
    wide: int
    high: int
    safe: tuple  # left, top, width, height


BANNERS = {
    "header": Banner(3840, 1646, (1097, 493, 1646, 661)),
    "search": Banner(3840, 2560, (836, 765, 2168, 1030)),
    "universal": Banner(5244, 2950, (1921, 660, 1402, 962)),
}
# From the foot of the lowest cloud to the peak, with the radius of the planet as one.
PLANET_HEIGHT = 2.6
DISTANCE = 14.0
WIDE = [(-0.78, 0.17), (-0.46, 0.29), (-0.05, 0.43), (0.36, 0.33), (0.70, 0.20)]
SMALL = [(-0.50, 0.19), (-0.14, 0.36), (0.27, 0.28), (0.56, 0.16)]
# Clouds away from the planet: right, up, nearer, size and form.
CLOUDS = [
    (-2.9, -0.70, 0.2, 0.85, WIDE), (2.7, -0.95, 0.4, 0.95, WIDE[::-1]), (-2.0, 0.95, -2.5, 0.45, SMALL),
    (2.3, 0.70, -2.0, 0.60, WIDE), (-4.7, 0.60, -1.5, 0.75, SMALL), (4.6, 0.95, -1.5, 0.62, SMALL[::-1]),
    (-5.1, -1.55, 1.0, 1.15, WIDE[::-1]), (5.0, -1.45, 0.8, 1.05, WIDE), (-0.9, -2.75, 0.5, 1.15, WIDE),
    (-3.0, -2.60, 0.2, 0.90, SMALL), (2.0, -2.95, 0.3, 1.25, WIDE[::-1]), (-3.5, 2.30, -3.0, 0.60, WIDE),
    (3.5, 2.45, -3.0, 0.50, SMALL), (0.9, 2.60, -4.0, 0.40, SMALL[::-1]),
]


def add_camera(scene, banner):
    """Turns the icon's view into a wide one, with the planet in the middle of the safe area."""
    left, top, _, high = banner.safe
    seen = PLANET_HEIGHT * banner.high / high
    camera = bpy.data.objects.new("Camera", bpy.data.cameras.new("Camera"))
    camera.data.sensor_fit = "VERTICAL"
    camera.data.angle_y = 2 * math.atan(seen / 2 / DISTANCE)
    middle_x, middle_y = left + banner.safe[2] / 2, top + high / 2
    camera.data.shift_x = (0.5 - middle_x / banner.wide) * banner.wide / banner.high
    camera.data.shift_y = middle_y / banner.high - 0.5
    camera.location = (0.0, -DISTANCE, 1.6)
    camera.rotation_euler = (Vector((0, 0, 0.12)) - camera.location).to_track_quat("-Z", "Y").to_euler()
    scene.collection.objects.link(camera)
    scene.camera = camera


def sky(wide, high, middle):
    """The sky of the icon, stretched over the whole width."""
    line = (np.arange(high) + 0.5) / high * 2 - 1
    down = np.repeat(line[:, None], wide, axis=1)
    right = np.repeat(((np.arange(wide) + 0.5 - middle[0]) / high * 2)[None, :], high, axis=0)
    stops = [(-1.0, (0.06, 0.13, 0.42)), (-0.3, (0.13, 0.38, 0.78)), (0.3, (0.38, 0.68, 0.95)),
             (0.7, (0.78, 0.82, 0.97)), (1.0, (1.0, 0.82, 0.76))]
    at = [stop for stop, _ in stops]
    colour = np.stack([np.interp(down, at, [c[i] for _, c in stops]) for i in range(3)], axis=2)
    above = middle[1] / high * 2 - 1
    glow = np.exp(-((right * 0.7) ** 2 + (down - above) ** 2) / 0.45)[..., None] * 0.34
    colour = colour + (1 - colour) * glow
    colour += np.random.default_rng(1).uniform(-0.5, 0.5, colour.shape) / 255
    return np.concatenate([colour, np.ones((high, wide, 1))], axis=2).clip(0, 1)


def main():
    folder, kind, *more = sys.argv[sys.argv.index("--") + 1:]
    banner = BANNERS[kind]
    scene = draw_icon.set_up(int(more[0]) if more else 128)
    scene.render.resolution_x, scene.render.resolution_y = banner.wide, banner.high
    scene.render.resolution_percentage = int(more[1]) if len(more) > 1 else 100
    add_camera(scene, banner)
    draw_icon.add_light("Sun", (-5.0, -5.5, 6.0), 2.0, 1000, (1.0, 0.91, 0.76))
    draw_icon.add_light("Evening", (4.5, 5.0, 2.5), 3.0, 700, (1.0, 0.62, 0.50), shines=False)
    # The area lights of the icon reach only the planet. The sun lights the clouds far out.
    sun = bpy.data.objects.new("Far sun", bpy.data.lights.new("Far sun", "SUN"))
    sun.data.energy, sun.data.angle, sun.data.color = 0.9, 0.2, (1.0, 0.90, 0.76)
    sun.rotation_euler = Vector((5.0, 5.5, -6.0)).to_track_quat("-Z", "Y").to_euler()
    scene.collection.objects.link(sun)
    planet.make_land(), planet.make_sea(), planet.make_trees(), planet.make_clouds()
    for number, (right, up, nearer, size, form) in enumerate(CLOUDS):
        planet.make_cloud(f"Far cloud {number}", (right, -nearer, up), size, form)
    with tempfile.TemporaryDirectory() as place:
        path = pathlib.Path(place) / "planet.png"
        scene.render.filepath = str(path)
        bpy.ops.render.render(write_still=True)
        things = pictures.read(path)
    high, wide, _ = things.shape
    left, top, safe_wide, safe_high = (n * high / banner.high for n in banner.safe)
    behind = sky(wide, high, (left + safe_wide / 2, top + safe_high / 2))
    pictures.write(pathlib.Path(folder) / f"{kind}.png", pictures.over(things, behind), has_alpha=False)


if __name__ == "__main__":
    main()
