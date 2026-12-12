#!/usr/bin/env python3
"""Takes pictures of a .glb the way a visitor sees it:
  Blender --background --python tools/avatar/take_pictures.py -- <file.glb> <prefix> <level> [view or view:pose or view:face ...]
With "guides" in place of the level, takes the raw pictures of the guides into the folder <prefix>.
"""
import sys
from pathlib import Path

sys.path.insert(0, str(Path(__file__).parent))

from definition import Definition  # noqa: E402
from people import posing  # noqa: E402
from people.guides import take  # noqa: E402
from people.poses import FACES, pose  # noqa: E402
from people.views import VIEWS, prepare, shoot, show_level  # noqa: E402


def main():
    file, prefix, level, *views = sys.argv[sys.argv.index("--") + 1:]
    definition = Definition()
    if level == "guides":
        take(file, Path(prefix), definition)
        return
    scene, rig, meshes = prepare(file)
    height = max((mesh.matrix_world @ vertex.co).z for mesh in meshes if mesh.name.startswith("Head")
                 for vertex in mesh.data.vertices)
    show_level(meshes, level)
    views = [each for view in views for each in
             ([f"{view[:-4]}:{name}" for name in definition.shapes] if view.endswith(":all") else [view])]
    for view in views or ("face", "body"):
        view, _, kind = view.partition(":")
        faces = {**FACES, **{name: {name: 1.0} for name in definition.shapes}}
        turns, up = pose("standing" if kind in faces or not kind else kind)
        face, moves = posing.express(meshes, faces.get(kind, {}), rig, definition["drives"])
        posing.apply(rig, {**turns, **face}, (0, up, 0), moves)
        shoot(scene, VIEWS[view], height, f"{prefix}-{view}{'-' + kind if kind else ''}.png")


if __name__ == "__main__":
    main()
