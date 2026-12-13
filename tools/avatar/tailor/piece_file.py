"""Saves a piece of clothing in the form that MakeHuman uses: each point hangs on a triangle
of the skin, so that it fits every figure. people/assets.py reads it."""
import json
from pathlib import Path

import bpy
import numpy as np
from mathutils.bvhtree import BVHTree

from people.figure import METRES
from people.parts import barycentric

# For each axis two points of the skin that are far apart on it. What lies over the skin
# grows as they move apart.
SCALES = {"x": (5399, 11998), "y": (791, 881), "z": (962, 5320)}
PACK = "vision_world_wardrobe"


def hung(points, form, allowed):
    """For each point the three points of the skin that hold it, their shares and the rest.
    `allowed` says which points of the skin may hold cloth. The legs of shorts touch each
    other, but neither may hang on the other leg."""
    trees = {}
    for side, other in (("left", "right"), ("right", "left")):
        leg = form.share_of(lambda bone: bone.startswith(other) and bone.endswith("Leg")) > 0.5
        triangles = [[face[0], face[k], face[k + 1]] for face in form.faces for k in range(1, len(face) - 1)
                     if allowed[face].all() and not leg[face].any()]
        trees[side] = triangles, BVHTree.FromPolygons(form.points.tolist(), triangles)
    rows = []
    for point in points:
        triangles, tree = trees["left" if point[0] > 0 else "right"]
        place, _, number, _ = tree.find_nearest(point.tolist())
        corners = triangles[number]
        shares = np.clip(barycentric(np.array(place), form.points[corners]), 0, 1)
        shares /= shares.sum()
        rows.append((corners, shares, (point - shares @ form.points[corners]) / METRES))
    return rows


def save(folder, name, title, piece, form, allowed, full_relief):
    """`piece` is (points, faces as [(point, uv), ...], uvs). `allowed` are the points of the skin
    that may hold it. With `full_relief` its slopes stay as large as its colors."""
    points, faces, uvs = piece
    home = Path(folder) / PACK / "files"
    here = home / "clothes" / name
    here.mkdir(parents=True, exist_ok=True)
    (home / "packs").mkdir(exist_ok=True)
    listing = home / "packs" / f"{PACK}.json"
    entries = json.loads(listing.read_text(encoding="utf-8")) if listing.exists() else {}
    entries[name] = {"author": "Vision World", "license": "CC0", "title": title}
    listing.write_text(json.dumps(entries, indent=2, sort_keys=True), encoding="utf-8")
    text = [f"# {title}", "# Made for Vision World, CC0", "basemesh hm08", f"name {name}",
            f"material {name}.mhmat", f"obj_file {name}.obj"]
    for number, (axis, (a, b)) in enumerate(SCALES.items()):
        text.append(f"{axis}_scale {a} {b} {abs(form.points[a, number] - form.points[b, number]) / METRES:.4f}")
    text.append("verts 0")
    for corners, shares, rest in hung(points, form, allowed):
        text.append(" ".join(str(corner) for corner in corners) + " " +
                    " ".join(f"{value:.5f}" for value in (*shares, *rest)))
    (here / f"{name}.mhclo").write_text("\n".join(text) + "\n", encoding="utf-8")
    lines = ["v " + " ".join(f"{value / METRES:.5f}" for value in point) for point in points]
    lines += [f"vt {u:.6f} {v:.6f}" for u, v in uvs]
    lines += ["f " + " ".join(f"{point + 1}/{uv + 1}" for point, uv in face) for face in faces]
    (here / f"{name}.obj").write_text("\n".join(lines) + "\n", encoding="utf-8")
    (here / f"{name}.mhmat").write_text(
        f"# CC0\nname {name}\ndiffuseTexture {name}_color.png\nnormalmapTexture {name}_normal.png\n"
        + ("reliefSize full\n" if full_relief else ""), encoding="utf-8")
    return here


def save_picture(path, pixels):
    """`pixels` are rows from the bottom, as they shall look."""
    high, wide = pixels.shape[:2]
    picture = bpy.data.images.new(path.stem, wide, high, alpha=False)
    solid = np.dstack([np.clip(pixels, 0, 1), np.ones((high, wide), np.float32)]).astype(np.float32)
    picture.pixels.foreach_set(solid.ravel())
    picture.filepath_raw, picture.file_format = str(path), "PNG"
    picture.save()
    bpy.data.images.remove(picture)
