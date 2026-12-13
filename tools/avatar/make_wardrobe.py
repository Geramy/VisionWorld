#!/usr/bin/env python3
"""Sews the clothes of tailor/pieces.py and saves them as a pack that make_people.py reads
like those of MakeHuman:
  Blender --background --python tools/avatar/make_wardrobe.py -- <sources> [names]
docs/avatar/Sources.md says what to put into <sources>. The pack goes into it as well.
"""
import sys
from pathlib import Path

import bpy
import numpy as np

sys.path.insert(0, str(Path(__file__).parent))

from definition import Definition  # noqa: E402
from people.sources import Sources  # noqa: E402
from tailor.dress_form import DressForm  # noqa: E402
from tailor.fallen import Fallen  # noqa: E402
from tailor.piece_file import save, save_picture  # noqa: E402
from tailor.pieces import PIECES  # noqa: E402


def make(name, piece, form, folder):
    cloth, panels = piece.sew(form, piece.cut, piece.cloth)
    fallen = Fallen(cloth, panels, piece.tiles, form.near(form.points, with_arms=True),
                    form.points if piece.lies_on_skin else None)
    fallen.trims = piece.style.trims(fallen, form, piece.cut)
    points, faces, uvs, _ = fallen.mesh()
    home = save(folder, name, piece.title, (points, faces, uvs), form, piece.held_by(form), bool(panels))
    np.savez_compressed(home / f"{name}.hang.npz", pins=fallen.pins().astype(np.float32))
    bake = fallen.baked(piece.style.DRAWN, piece.fabric, piece.dye, piece.thread)
    save_picture(home / f"{name}_color.png", bake.color_picture())
    save_picture(home / f"{name}_normal.png", bake.normal_picture())
    print(f"{name}: {sum(len(face) - 2 for face in faces)} triangles, "
          f"{fallen.metres / 1.024:.2f} mm for a pixel of a picture of 1024")


def main():
    sources, *names = sys.argv[sys.argv.index("--") + 1:]
    sources = Sources(sources)
    bpy.ops.wm.read_factory_settings(use_empty=True)
    forms = {}
    for name in names or PIECES:
        piece = PIECES[name]
        if piece.body not in forms:
            forms[piece.body] = DressForm(sources, Definition(), piece.body)
        make(name, piece, forms[piece.body], sources.packs)


if __name__ == "__main__":
    main()
