# Make a body

You need Blender and `tools/avatar/template/template.blend`. The template is a finished body with all bones, weights and points, so you only change its form.

![The template in four poses](pictures/poses.jpg)

## Steps

1. Open `template.blend` and save it under a new name. The body looks along -Y: press Numpad 1 to see its face.
2. Select `Body` and change its form in Sculpt Mode or Edit Mode. **Do not move the ring of points at the neck** where head and body meet. With it untouched, every head fits your body. In Edit Mode, the points of the ring are the open edge at the top of `Body`: Select > All by Trait > Non Manifold finds them. Hide them with H.
3. If arms or legs get longer or shorter, move the joints too. Select the armature `VWSkeleton`, go to Edit Mode, and move the joints into the middle of the limb. Keep the directions of the bones. [Sizes.md](Sizes.md) says how far you may go.
4. Make clothes as part of `Body`, or as meshes of their own with any name that is not in the list below. A mesh of your own needs an Armature modifier with `VWSkeleton`. Copy its weights from the body: select `Body`, then your mesh with Shift, go to Weight Paint Mode, Weights > Transfer Weights, and choose "By Name" for the source layers.
5. Delete the skin that nobody sees under clothes, so that it cannot come through. Let it go on for about 6 cm under every collar, sleeve and hem, and turn each edge of cloth in, like a sewn hem: people come as near as 30 cm and look into it. This also makes room: the template uses 29,328 of the 30,000 triangles that a person may have. If it is still too much, give the clothes a Decimate modifier and apply it before the export. `Head` cannot be thinned like that, because it has shape keys.
6. Test it. In Pose Mode, turn the upper arms down, bend the elbows and knees, and make a fist. Afterwards Pose > Clear Transform > All.
7. Select all meshes and the armature and choose Object > Apply > All Transforms.
8. Move the points back onto the skin where the form has changed. They are the empties named `point_...`.
9. Export: File > Export > glTF 2.0, format "glTF Binary (.glb)". Turn "Animation" off and keep everything else as it is. "Apply Modifiers" must stay off, or the face shapes are lost.
10. Check the file: `python3 tools/avatar/check_avatar.py my_body.glb`. [Checking.md](Checking.md) explains each message.

## Names

| Mesh | What it is |
| --- | --- |
| `Body` | The body below the neck ring, with its clothes |
| `Head` | The head above the ring, see [MakeAHead.md](MakeAHead.md) |
| `Eyes`, `Teeth`, `Tongue`, `Brows`, `Lashes` | Belong to the head |
| `Body_LOD1`, `Head_LOD1` and so on | Simpler versions for further away, see [Sizes.md](Sizes.md) |

A file may hold only a body, only a head, or both. For a body alone, delete the meshes of the head before the export and keep the whole armature.

## A body you already have

- **From Mixamo:** rename the bones with the table in [Skeleton.md](Skeleton.md). The check recognises the usual names and says what each one is called here.
- **From VRM:** the names are the same already.
- **From MakeHuman:** `tools/avatar/make_people.py` shows the whole way, and [Sizes.md](Sizes.md) lists which of its forms belongs to which slider.
- Put it into the T-pose, apply the pose as the rest pose, and scale it to metres.
- The neck needs the ring of the template if other heads shall fit. Without it, the body only fits the head it came with. The check says so.

## What bends by itself

A body with weights alone gets thin where it bends: the seat of somebody who sits, knees, elbows and shoulders. You need not do anything about it. `pack_people.py` works out what is missing from your points and weights, for clothes as well. It only works with smooth weights: a point next to a joint belongs to both bones.

## What moves badly

Arms that are raised far pull the sides of the chest with them. There is no cloth that swings. Coats follow the bones. A bob goes with the head, and hair that reaches below the shoulders lies on them. For skirts there are [four bones of their own](Skeleton.md#helpers-for-skirts), which keep the cloth around both legs.
