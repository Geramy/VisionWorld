"""Builds the film and renders it.

  blender -b --factory-startup --python film/build.py -- [--out DIR] [--scale 100]
      [--samples 96] [--no-blur] [--frames 1,60,120 | --start A --end B --step N] [--save FILE.blend]
"""
import argparse
import os
import sys
import time
import bpy

HERE = os.path.dirname(os.path.abspath(__file__))
sys.path.insert(0, HERE)
sys.dont_write_bytecode = True
import common, env, terrain, ocean, city, flora, islands, giant, ship, network, titles, lighting, camera, render  # noqa: E402

ap = argparse.ArgumentParser()
ap.add_argument('--out', default=os.path.join(common.ROOT, 'frames'))
ap.add_argument('--scale', type=int, default=100)
ap.add_argument('--samples', type=int, default=96)
ap.add_argument('--no-blur', action='store_true')
ap.add_argument('--frames')
ap.add_argument('--start', type=int, default=1)
ap.add_argument('--end', type=int, default=common.LAST)
ap.add_argument('--step', type=int, default=1)
ap.add_argument('--save')
a = ap.parse_args(sys.argv[sys.argv.index('--') + 1:] if '--' in sys.argv else [])

t0 = time.time()
for o in list(bpy.data.objects):
    bpy.data.objects.remove(o, do_unlink=True)
for part in (env, terrain, ocean, city, flora, islands, giant, ship, titles, network, lighting, camera):
    t = time.time()
    part.build()
    print(f'{part.__name__}: {time.time() - t:.1f} s', flush=True)
render.settings(a.scale, a.samples, not a.no_blur, a.out)
render.lens()
print(f'built in {time.time() - t0:.1f} s', flush=True)
if a.save:
    bpy.ops.wm.save_as_mainfile(filepath=os.path.abspath(a.save))
sc = bpy.context.scene
wanted = [int(f) for f in a.frames.split(',')] if a.frames else range(a.start, a.end + 1, a.step)
for f in wanted:
    path = os.path.join(a.out, f'f_{f:04d}.png')
    if os.path.exists(path) and os.path.getsize(path) > 0:
        continue                            # already rendered: carry on where we stopped
    t = time.time()
    sc.frame_set(f)
    sc.render.filepath = path + '.part.png'
    bpy.ops.render.render(write_still=True)
    os.replace(path + '.part.png', path)
    print(f'frame {f}: {time.time() - t:.1f} s', flush=True)
