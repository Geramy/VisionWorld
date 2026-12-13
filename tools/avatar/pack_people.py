#!/usr/bin/env python3
"""Makes the people small and quick for the headset:
  python3 tools/avatar/pack_people.py <folder with .glb files> <output>
The output holds one .vwperson for each person and the textures that they share, and a
.vwform for the sliders where make_people.py left a .slides.npz beside the .glb. Give
the folder to CMake as VW_PEOPLE_DIR to put them into the app. The app never reads a
.glb: what it would have to work out from one, such as how dark it is under a chin, is
worked out here, once. Keep the originals for editing.
Needs numpy and Pillow, and Xcode's TextureConverter.
"""
import argparse
import sys
from pathlib import Path

import numpy as np

sys.path[:0] = [str(Path(__file__).parent), str(Path(__file__).parents[1] / "ground")]

from definition import Definition  # noqa: E402
from glb import Glb  # noqa: E402
from packing.form_file import Form, form_bytes, split_surfaces  # noqa: E402
from packing.joints import Joints  # noqa: E402
from packing.mesh import with_moved_first  # noqa: E402
from packing.person_file import PersonFile  # noqa: E402
from packing.person_mesh import CLOTH, HAIR, SKIN, WET, Reader  # noqa: E402
from packing.shade import Skin, shade  # noqa: E402
from packing.textures import Textures  # noqa: E402

SURFACES = {SKIN: ("Head", "Body", "Tongue"), HAIR: ("Hair", "Beard", "Brows", "Lashes"), WET: ("Eyes", "Teeth")}


def surface(name):
    return next((kind for kind, starts in SURFACES.items() if name.startswith(starts)), CLOTH)


def add_joint_shapes(mesh, joints, definition):
    """They are counted on after the face shapes."""
    for name, offsets in joints.shapes(mesh.points, mesh.bones, mesh.weights).items():
        mesh.moves[len(definition.shapes) + definition.joint_shapes.index(name)] = offsets


def main():
    parser = argparse.ArgumentParser(description=__doc__.splitlines()[0])
    parser.add_argument("people", type=Path)
    parser.add_argument("output", type=Path)
    options = parser.parse_args()
    definition = Definition()
    textures = Textures(options.output)
    # The app knows levels whose joints keep their form by the points that shapes move.
    has_shapes = [level["shapes"] > 0 for level in definition.levels()]
    for file in sorted(options.people.glob("*.glb")):
        reader = Reader(Glb(file.read_bytes()), definition, textures, surface)
        meshes = [reader.level(number) for number in range(len(has_shapes))]
        joints = Joints(definition, reader.places)
        for mesh, shaped in zip(meshes, has_shapes):
            if shaped:
                add_joint_shapes(mesh, joints, definition)
        meshes = [with_moved_first(mesh) for mesh in meshes]
        is_cloth = np.array([material.kind == CLOTH for material in reader.materials])
        shade(meshes, Skin(definition, reader.places), is_cloth)
        materials, sliders = reader.materials, file.with_suffix(".slides.npz")
        form = Form(sliders, definition) if sliders.exists() else None
        if form:
            materials, slots = split_surfaces(form, meshes, materials, surface)
        person = PersonFile(reader.places[:len(definition.bones)], materials, reader.pieces, meshes)
        packed = person.bytes()
        (options.output / f"{file.stem}.vwperson").write_bytes(packed)
        if form:
            (options.output / f"{file.stem}.vwform").write_bytes(form_bytes(form, meshes, slots, person.point_bytes()))
        counts = [[len(triangles) for triangles in mesh.triangles] for mesh in meshes]
        print(f"{file.stem}: {file.stat().st_size / 1e6:.2f} MB is now {len(packed) / 1e6:.2f} MB, triangles {counts}")
    print(f"{len(textures.sizes)} textures: {textures.finish() / 1e6:.2f} MB, used {textures.uses} times, "
          f"and {textures.fine_bytes / 1e6:.2f} MB of 2048 pixels")


if __name__ == "__main__":
    main()
