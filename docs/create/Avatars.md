# Make a whole avatar

| | |
|---|---|
| Choosing one of our people, with skin, hair and clothes | **Works today** |
| The template, all names, and the check on your computer | **Work today** |
| Choosing your own file in the app, trying it on and wearing it | **Coming** |
| Files in the VRM format | **Planned** |

What you make today and what passes the check will fit when the app takes it. The names and places
of bones are version 1, and nothing in it will be taken away.

## What an avatar is

- One `.glb` in metres, in the T-pose, looking along Blender's -y.
- A **skeleton** with our bones. Every avatar has the same, so every movement, hat and head fits
  every body.
- **Meshes:** `Body` and `Head`, and what belongs to the head: `Eyes`, `Teeth`, `Tongue`, `Brows`,
  `Lashes`.
- **52 face shapes**, so that the face can speak and smile.
- **Points** where glasses, hats and things in the hand hang.
- Up to four **versions**, from near to the horizon.

It need not be a human. A robot or a fox is welcome, as long as it has a head, two arms and two legs
at about these places.

## What you need

1. [Blender](https://www.blender.org), free.
2. Our template and the check. On [our page](https://github.com/Geramy/VisionWorld) choose Code >
   Download ZIP and unpack it. They are in `tools/avatar`.
3. Python 3 for the check. Most Macs and Linux machines have it.

## Two ways

**Change the template.** It is a finished body, and you only change its form. This is the shortest
way to a person, and [Make a body](../avatar/MakeABody.md) has every step.

**Start from an empty file.** This is the way for robots, animals and bodies that you have already.
It follows here.

## From an empty file to a body that passes

![A robot of simple boxes with the head of the template](pictures/robot.jpg)

*Made by a program, `tools/guide/make_robot.py`, which follows steps 1 to 6, 10 and 11. The check says: "fits the skeleton".*

1. **Empty file.** Open Blender, choose File > New > General, and delete everything.
2. **Fetch the skeleton.** File > Append, choose `tools/avatar/template/template.blend`, open
   "Object", and select everything in it. You now have the skeleton `VWSkeleton`, a head, a body,
   and the empties named `point_...`.
3. **Keep the ring.** Select `Body` and go to Edit Mode. The open edge at its top is the ring of 42
   points where every head meets every body. Choose Select > All by Trait > Non Manifold, then
   Select > More once, Select > Invert, and delete the points. A narrow band is left. Never move it.
4. **Build your body** around the bones. For a robot: one box from each joint to the next. For an
   animal or a person: one smooth mesh.
5. **Tie each part to its bone.** A stiff part follows one bone. Select it, make a vertex group with
   the exact name of the bone, such as `leftUpperArm`, and assign all points with weight 1. A soft
   body needs smooth weights: select it, then the skeleton with Shift, and choose Object > Parent >
   With Automatic Weights. Then look at elbows, knees and shoulders. At most 4 bones may move one
   point.
6. **Join.** Select all parts, the band with the ring last, and choose Object > Join. Everything is
   now `Body` and follows `VWSkeleton`.
7. **Try it.** Select the skeleton, go to Pose Mode and turn arms, knees and fingers. Then Pose >
   Clear Transform > All.
8. **Move the points.** The empties `point_...` belong onto the surface of your body: the hat onto
   the head, the watch onto the wrist. Move them, and leave their names and bones as they are. [All
   points](../avatar/AttachThings.md#all-points)
9. **Apply:** select everything, Object > Apply > All Transforms.
10. **Export:** File > Export > glTF 2.0, "glTF Binary (.glb)". Turn "Animation" off. "Apply
    Modifiers" stays off, or the face shapes are lost.
11. **Check:**

``` python3 tools/avatar/check_avatar.py my_robot.glb ```

It says "fits the skeleton", or names each fault and what to do. [All
messages](../avatar/Checking.md#all-messages)
12. **Make the simpler versions,** below.

If your arms or legs are longer or shorter than those of the template, move the joints into the
middle of the limb in Edit Mode of the skeleton, before step 5. Keep the directions of the bones.
[How far you may go](../avatar/Sizes.md#how-different-a-body-may-be)

## Bones

You need not know them by heart. The [table of all bones](../avatar/Skeleton.md#all-bones) has
names, parents, places, and what Mixamo calls them. "Needed" ones must be there. Good to know:

- **Hands are the most honest part.** The headset follows every finger. [Making
  hands](../avatar/Hands.md#making-hands)
- **Elbows, spine and legs are guessed** from head and hands. So make a body that looks right when
  they are a little off.
- **Skirts** get [four bones of their own](../avatar/Skeleton.md#helpers-for-skirts).

## The face

A face without shapes works, but it stays still. With the head of the template you have all 52. If
you make your own, begin with those that the [simple
versions](../avatar/Sizes.md#versions-for-each-distance) use as well, such as `eyeBlinkLeft`,
`eyeBlinkRight`, `jawOpen` and the two smiles. [All face shapes, with
pictures](../avatar/FaceShapes.md)

## Versions for each distance

A crowd is only possible when most people in it are simple. This is the most important thing for a
fast avatar:

<!-- table: levels -->

| Version | Mesh names | Used | Triangles, all meshes together | Largest picture | Bones | Face shapes |
| --- | --- | --- | --- | --- | --- | --- |
| near | `Head`, `Body` | up to 2.5 m | 30,000 | 2048 x 2048 | 65 | 52 |
| middle | `Head_LOD1`, `Body_LOD1` | up to 6 m | 8,000 | 1024 x 1024 | 65 | 15 |
| halfway | `Head_LOD2`, `Body_LOD2` | up to 11 m | 3,400 | 1024 x 1024 | 65 | 15 |
| far | `Head_LOD3`, `Body_LOD3` | up to 22 m | 1,500 | 256 x 256 | 22 | 0 |
| remote | `Head_LOD4`, `Body_LOD4` | up to 40 m | 650 | 256 x 256 | 22 | 0 |
| horizon | `Head_LOD5`, `Body_LOD5` | further | 300 | none, colors of the points | 13 | 0 |

<!-- end -->

Only the first is needed. Making the others:

1. Copy `Body` and `Head` and add `_LOD1` to their names.
2. Give `Body_LOD1` a Decimate modifier and apply it. A mesh with shape keys cannot be thinned like
   that: first delete the shape keys that this version does not need, or make the head's version
   from a copy without any.
3. Do the same from there for each of the next ones. The last, `_LOD5`, has no picture, only
   colours at its points.
4. Look at each from its distance. The outline must stay: shoulders, hair, skirt.

The app will make missing versions itself. That is **coming**, and your own will look better.

## Limits

<!-- table: limits -->

| What | Allowed |
| --- | --- |
| Height of the body | 1.2 to 2.3 m |
| Length of each part | 60% to 160% of the template |
| Direction of a bone | up to 15 degrees from the template |
| Lowest point | within 2 cm of the ground |
| Points of the neck ring | within 0.5 mm |
| Attachment points | within 25 cm of their place on the body |

<!-- end -->

<!-- table: budgets -->

| What | At most |
| --- | --- |
| Bones that move one point | 4 |
| Size of the .glb file | 20 MB |

<!-- end -->

## An avatar you have already

| From | What fits | What to do |
|---|---|---|
| Mixamo | The bones, under other names | Rename them, see the [table](../avatar/Skeleton.md#all-bones). The check says what each one is called here |
| MakeHuman | Form, clothes, skins | [Sources](../avatar/Sources.md) shows how our own people are made of it |
| A scan | The form | Make a simple mesh over it and go on with step 5 |
| VRM 1.0 | See below | |

### VRM: planned

VRM files are `.glb` files with another ending, and our skeleton uses the names and the rest pose of
VRM 1.0. So most of it would fit. The app does not read them yet. What would happen with each part:

| In a VRM file | Here |
|---|---|
| Humanoid bones | Same names, same T-pose |
| Bones in the palm | VRM has only that of the thumb. We do without the others |
| Expressions such as `happy` or `aa` | Not used. We need the 52 shapes of ARKit. Many makers add them under these names |
| Spring bones for hair and cloth | Left out. Nothing swings yet |
| Toon look (MToon) | Left out. The avatar stands in our sunlight like everything else |
| Looking at somebody (look-at) | Our own movements do that |
| The licence inside the file | Counts. If it forbids use by others or changes, do not bring the file |
| Height, face and hands | The same check as for every body |

## Who may be what

Your avatar must not be a real person without their yes, and not naked. See the [rules of the
world](Rules.md).
