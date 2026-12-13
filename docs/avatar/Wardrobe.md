# The wardrobe

Our own clothes are not drawn by hand. `tools/avatar/make_wardrobe.py` cuts each piece from flat cloth, sews it around a body and lets it fall, so that its folds are real ones. The result is a pack of CC0 pieces in the form of MakeHuman's clothes. Everything that works for those works for ours: each piece fits every body and follows every slider.

```
Blender --background --python tools/avatar/make_wardrobe.py -- <sources> [names]
Blender --background --python tools/avatar/make_people.py -- <sources> <folder> ada.beach
```

`<sources>` is the folder of [Sources.md](Sources.md). The first command puts the pack `vision_world_wardrobe` into it. Without names it makes all pieces, which takes a few minutes.

## Which files do what

All are in `tools/avatar/tailor`.

| File | What it does |
| --- | --- |
| `pieces.py` | The list of all pieces: how each is cut, of which cloth, and in which colors |
| `dress_form.py`, `measures.py` | The body that a piece is cut for, and its measures |
| `trousers.py`, `shirt_cut.py` | Cut the cloth |
| `garment.py`, `shirt.py`, `collar.py` | Sew it together |
| `weave.py`, `draping.py` | Let it fall |
| `wrapped.py`, `trunk.py` | Swimwear, which does not fall: it is wrapped around the body |
| `chinos.py`, `swim_shorts.py`, `t_shirt.py`, `button_shirt.py`, `sleeveless.py`, `swimwear.py` | What a tailor adds: seams, stitches, pockets, hems |
| `flip_flops.py`, `sun_hat.py`, `sunglasses.py` | Things that are not made of cloth |
| `trims.py`, `tiles.py` | Buttons, belt loops and cords, which are shapes of their own |
| `fabric.py`, `prints.py` | Twill, plain cloth, jersey, swimwear; stripes and palm leaves |
| `fallen.py`, `baking.py` | The simple mesh that people wear, and its pictures |
| `piece_file.py` | Saves it |

Everything is in metres. A stitch is 3 mm long and a button 17 mm wide on shorts and 11 mm on a shirt, as in real clothes.

## A new piece

1. Add it to `PIECES` in `pieces.py`. Another color or length needs one line.
2. Add its name to `people/slots.json`, and to `people/wardrobe.json` with the next free number. Numbers are sent to other players, so never change one.
3. Add the colors that suit it to `people/colors.json`.
4. Put it on somebody in `people/sets.json`, make that person, and look at the result with `check_openings.py` ([Checking.md](Checking.md)).

`people/sets.json` holds the same eight people in other clothes. A set is called like `ada.beach`, and has one number for all people in `wardrobe.json`, from 200. The piece that lies on top comes first in `clothes`: a shirt that hangs over the shorts comes before them, and one that is tucked in comes after them. Open shoes are `sandals`, because they cover no skin. A hat is a `hat`, and glasses are `glasses`.

The app reads a person in such clothes only when somebody near wears them. It takes about 0.04 s for a person on a Mac, beside the drawing, and until then they are seen in their own clothes. `Screen.ClothesWhenWorn` checks that.

## Held and free

Beside each piece lies `<name>.hang.npz`. Its list `pins` has a number for each point: 1 where the cloth is held to the body, as at a waistband or on the shoulders, and 0 where it hangs freely, as at a hem.
