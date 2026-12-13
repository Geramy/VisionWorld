#!/usr/bin/env python3
"""Makes the clothed people of people/cast.json and people/sets.json from MakeHuman's free files:
  Blender --background --python tools/avatar/make_people.py -- <sources> <output> [names]
docs/avatar/Sources.md says what to put into <sources>.
"""
import sys
from pathlib import Path

import numpy as np

sys.path.insert(0, str(Path(__file__).parent))

from definition import Definition  # noqa: E402
from people.beard import beard_on  # noqa: E402
from people.cast import cast  # noqa: E402
from people.colors import NAME, number_pieces, pieces, suiting  # noqa: E402
from people.covering import hair_over, layer  # noqa: E402
from people.hair_edge import hanging, on_ears, ragged, rooted, short_hairs, strands  # noqa: E402
from people.levels import further, near  # noqa: E402
from people.person import Maker  # noqa: E402
from people.pictures import Pictures, average, pixels_of, save_pixels  # noqa: E402
from people.places import Places  # noqa: E402
from people.scene import Scene, add_material, clear, save_glb  # noqa: E402
from people.sideburns import cut, sideburns  # noqa: E402
from people.sliding import save as save_slides  # noqa: E402
from people.slots import colors_of, slots_of  # noqa: E402
from people.sources import Sources  # noqa: E402
from people.thinning import count  # noqa: E402
from people.tucking import tucked_in  # noqa: E402

ROUGH = {"Head": 0.5, "Body": 0.5, "Eyes": 0.1, "Teeth": 0.3, "Tongue": 0.4, "Hair": 0.75, "Glasses": 0.15,
         "Brows": 1.0, "Lashes": 1.0, "Beard": 1.0}  # With 1 short hairs do not shine, as PersonLight.h knows.
# Fine hairs blend with the skin behind them. Thick hair is cut out, so that its layers
# need no sorting.
CUTOFF = {"Brows": 0, "Lashes": 0}


def make(maker, places, wishes, folder):
    clear()
    definition = maker.definition
    person = maker.make(wishes)
    scene = Scene(definition, person.bones)
    scene.add_points(places.on(person))
    pictures = Pictures(folder / "pictures" / wishes["name"])
    skirts = wishes.get("skirts", ())
    parts = layer(person.parts, maker.ring, maker.names, skirts)
    parts = tucked_in(parts, person.parts)
    materials, made_from = {}, {}
    for part in parts:
        look = part.material
        key = (str(look.color_file or part.name), look.color, str(look.paint), look.see_through)
        if key not in materials:
            materials[key] = add_material(
                part.name, look.color, pictures.color(part), pictures.normal(part),
                CUTOFF.get(part.name, 0.4) if look.see_through else None, ROUGH.get(part.name, 0.8),
                thin=part.name.startswith("Clothes"))
        else:
            pictures.made[part.name] = pictures.made[next(name for name, m in made_from.items() if m == key)]
        made_from[part.name] = key
    shade_skin(parts, pictures, definition, wishes)
    for name, piece in pieces(wishes).items():
        if colors := suiting(piece, average(pictures.made[name])):
            materials[made_from[name]][NAME] = colors
    pixels = {name: pixels_of(picture) for name, picture in pictures.made.items() if picture}
    levels = list(definition.levels())
    detailed = near(parts, levels[0]["triangles"], maker.ring)
    for part in detailed:
        scene.add_part(part, materials[made_from[part.name]])
    sizes, meshes = [sum(count(part) for part in detailed)], list(detailed)
    for level in levels[1:]:
        simple, look = further(parts, level, definition, pixels, maker.ring)
        picture = pictures.keep(simple.name, look) if look is not None else None
        scene.add_part(simple, add_material(simple.name, color_image=picture, cutoff=0.5 if picture else None,
                                            rough=0.7, thin=True))
        sizes.append(count(simple))
        meshes.append(simple)
    names = [part.name for part in parts]
    slots = slots_of(names, wishes)
    save_slides(folder / f"{wishes['name']}.slides.npz", person.slides, meshes, names, slots,
                colors_of(parts, slots, pictures, pixels, definition.landmarks))
    save_glb(folder / f"{wishes['name']}.glb")
    number_pieces(folder / f"{wishes['name']}.glb", names)
    print(wishes["name"], "triangles:", *sizes)


def shade_skin(parts, pictures, definition, wishes):
    """Paints a short beard, and darkens the skin under the hair, so that it begins softly
    and not like a wig."""
    parts = {part.name: part for part in parts}
    if "stubble" in wishes:
        pictures.shade(pictures.made["Head"], parts["Head"], beard_on(parts["Head"], definition.landmarks),
                       wishes["stubble"], grain=0.5)
    if "Hair" in parts:
        head = parts["Head"]
        at = {name: head.points[head.numbers == definition.landmarks[name]["point"]][0]
              for name in ("left_eye_outer", "left_ear")}
        cheeks = (head.points[:, 1] < at["left_eye_outer"][1]) & (head.points[:, 2] > at["left_ear"][2] + 0.012)
        grown = np.zeros(len(head.points))
        if wishes.get("sideburns"):
            eye, ear = at["left_eye_outer"], at["left_ear"]
            save_pixels(pictures.made["Hair"], cut(pixels_of(pictures.made["Hair"]), parts["Hair"],
                                                   sideburns(parts["Hair"].points, eye, ear, 1)))
            grown = sideburns(head.points, eye, ear, 0) * cheeks * 0.7
        hair = pixels_of(pictures.made["Hair"])
        high, wide = hair.shape[:2]

        def solid(uv):
            return hair[int(uv[1] * high) % high, int(uv[0] * wide) % wide, 3] > 0.5

        covered = np.maximum(hair_over(head, parts["Hair"], solid, cheeks), grown)
        color, roots = average(pictures.made["Hair"]), rooted(parts["Hair"], head)
        pictures.shade(pictures.made["Head"], head, covered, color, grain=0.35 if grown.any() else 0)
        if roots.any():
            skin = pixels_of(pictures.made["Head"])
            bare = np.maximum(cheeks, on_ears(head.points, at["left_ear"]))
            hairs = short_hairs(head, covered, bare, skin.shape[:2])[:, :, None]
            skin[:, :, :3] = skin[:, :, :3] * (1 - hairs) + color * hairs
            save_pixels(pictures.made["Head"], skin)
            save_pixels(pictures.made["Hair"], ragged(hair, parts["Hair"], roots))
        else:
            save_pixels(pictures.made["Hair"], strands(hair, parts["Hair"], hanging(parts["Hair"], at["left_ear"])))


def main():
    sources, folder, *names = sys.argv[sys.argv.index("--") + 1:]
    folder = Path(folder)
    folder.mkdir(parents=True, exist_ok=True)
    maker = Maker(Sources(sources), Definition())
    places = Places(maker.definition, maker.standard())
    for wishes in cast():
        if not names or wishes["name"] in names:
            make(maker, places, wishes, folder)


if __name__ == "__main__":
    main()
