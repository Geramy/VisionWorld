#!/usr/bin/env python3
"""Makes the body that artists start from, as template.blend and template.glb:
  Blender --background --python tools/avatar/make_template.py -- <sources> <folder>
docs/avatar/Sources.md says what to put into <sources>.
"""
import gzip
import re
import sys
from pathlib import Path

sys.path.insert(0, str(Path(__file__).parent))

import bpy  # noqa: E402
import numpy as np  # noqa: E402

from definition import Definition  # noqa: E402
from people.driving import drive_bones  # noqa: E402
from people.levels import NEAR_AT_MOST  # noqa: E402
from people.person import Maker  # noqa: E402
from people.pictures import Pictures  # noqa: E402
from people.places import Places  # noqa: E402
from people.scene import Scene, add_material, clear, save_glb  # noqa: E402
from people.sources import Sources  # noqa: E402
from people.thinning import thin  # noqa: E402

# The whole skin is there, so less is left for the teeth.
AT_MOST = {**NEAR_AT_MOST, "Teeth": 1200}
COLORS = {"Head": (0.62, 0.42, 0.32), "Body": (0.62, 0.42, 0.32), "Brows": (0.08, 0.05, 0.03),
          "Lashes": (0.03, 0.02, 0.02)}
LOOK = {"eyebrows": "eyebrow001", "eyelashes": "eyelashes02"}
# The measured positions are rounded to this in skeleton.json, in metres.
ROUNDED = 0.0002


def check(definition, person):
    for bone, place in person.bones.items():
        away = np.linalg.norm(place - definition.position(bone))
        assert away < ROUNDED, f"{bone} lies {away * 1000:.1f} mm from its place in skeleton.json"


def dress(body):
    """Colors the middle of the body, so that the template can be shown anywhere."""
    body.data.materials.append(add_material("Undersuit", (0.10, 0.13, 0.17), rough=0.8))
    bare = {group.index for group in body.vertex_groups if group.name.endswith(("UpperArm", "LowerLeg", "neck"))}
    for face in body.data.polygons:
        skin = sum(entry.weight for corner in face.vertices for entry in body.data.vertices[corner].groups
                   if entry.group in bare) / len(face.vertices)
        face.material_index = int(0.74 < face.center.z < 1.44 and abs(face.center.x) < 0.2 and skin < 0.45)


def main():
    sources, folder = sys.argv[sys.argv.index("--") + 1:]
    folder = Path(folder)
    folder.mkdir(parents=True, exist_ok=True)
    clear()
    maker = Maker(Sources(sources), Definition())
    person = maker.standard(**LOOK)
    check(maker.definition, person)
    scene = Scene(maker.definition, person.bones)
    scene.add_points(Places(maker.definition, person).on(person))
    pictures = Pictures(folder / "pictures")
    for part in person.parts:
        color = COLORS.get(part.name, (1, 1, 1))
        see_through = part.material.see_through
        material = add_material(part.name, color, pictures.color(part), None, 0 if see_through else None,
                                0.1 if part.name == "Eyes" else 0.6)
        thing = scene.add_part(thin(part, AT_MOST.get(part.name, 10 ** 6)), material)
        if part.name == "Body":
            dress(thing)
    save_glb(folder / "template.glb")
    drive_bones(scene)
    bpy.ops.file.pack_all()
    for picture in bpy.data.images:
        picture.filepath = picture.filepath_raw = ""
        for packed in picture.packed_files:
            packed.filepath = picture.name
    save_blend(folder / "template.blend")


def save_blend(path):
    """Saves without the paths of this computer, which Blender leaves in unused corners."""
    bpy.ops.wm.save_as_mainfile(filepath=str(path), compress=False)
    home = re.escape(str(Path.home()).lstrip("/").encode())
    data = re.sub(b"/?" + home + rb"[^\0]*", lambda found: bytes(len(found[0])), path.read_bytes())
    path.write_bytes(gzip.compress(data, mtime=0))


if __name__ == "__main__":
    main()
