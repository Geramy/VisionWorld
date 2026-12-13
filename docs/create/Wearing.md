# Clothes and things to wear

| | |
|---|---|
| Choosing among our clothes, hats and glasses, and colouring them | **Works today** |
| Your own clothes | **Coming** |
| Your own hats, glasses, watches and tools on a point of the body | **Coming** |

There are two kinds, and they are made differently:

| | Things on a point | Clothes that bend |
|---|---|---|
| For | Hats, glasses, watches, rings, bags, swords, cups | Shirts, trousers, skirts, shoes, gloves |
| What it is | An [object](Objects.md) with one more point | A mesh that follows the bones |
| Difficulty | Easy | Harder |

## Things on a point

Every body has the same named points: `head_top`, `face`, `left_wrist`, `right_hand` and [about
forty more](../avatar/AttachThings.md#all-points). Your thing has a point of its own. When somebody
puts it on, both points meet, with the same up and the same forward.

1. Make the thing as an [object](Objects.md), in its real size. Open
   `tools/avatar/template/template.blend` beside it to try it on.
2. Add an Empty where the body holds it, and name it:

<!-- table: object-points -->

| On the object | Meets on the body | For |
| --- | --- | --- |
| `grip` | `left_hand`, `right_hand` | Where a hand holds the object. Up is along the handle towards the thumb, forward is where the knuckles point |
| `second_grip` | `left_hand`, `right_hand` | Where the other hand holds a thing for two hands, such as a spade |
| `wear` | any point | What lies on the body point when the object is worn |
| `seat` | `seat` | Where the body rests on it. Up is away from the seat, forward is where the person looks |

<!-- end -->

3. Turn the Empty. In Blender its Z axis is up and its -Y axis is forward.
4. Export everything into one `.glb`.

| Thing | Where the Empty goes |
|---|---|
| Hat | `point_wear` inside, where the top of the head touches it |
| Glasses | `point_wear` in the middle, where they sit on the nose |
| Watch | `point_wear` in the middle of the wrist, not on the dial |
| Cup, torch, sword | `point_grip` in the middle of the handle. Up is towards the thumb |

Two things to look out for:

- **Heads differ.** Try the thing on more than one, and leave a finger's width between hat and head.
- **It is seen from very near,** by the one beside you and by yourself in a mirror. Glasses may have
  1,000 triangles. But keep simpler versions: in a crowd they are a few points wide.

## Clothes that bend

You make clothes **on a body** and take over how the body moves.

1. Open the template and save it under a new name. Make the shirt as a mesh of its own around
   `Body`, with about 5 mm of air.
2. Take over the weights: select `Body`, then your shirt with Shift, go to Weight Paint Mode,
   Weights > Transfer Weights, and choose "By Name" for the source layers.
3. Give the shirt an Armature modifier with `VWSkeleton`.
4. **Turn every edge in,** like a sewn hem: collar, cuffs, bottom. People come as near as 30 cm and
   look into it.
5. Try it in Pose Mode: arms up, arms forward, sit, a long step. Where skin comes through, move the
   cloth out a little or smooth its weights.
6. Delete the skin below, up to about 6 cm from each edge.
7. For a whole person, look at every step with our tool for [clothes while
   moving](../avatar/Checking.md#clothes-while-moving).

These are the places where clothes are worn. One body wears one thing at each:

<!-- table: look-slots -->

| Place | For |
| --- | --- |
| `skin` | The pictures of the skin; its tint is the tone |
| `eyes` | The iris |
| `eyebrows` | Eyebrows and eyelashes |
| `hair` | Hair on the head |
| `beard` | Beard and moustache |
| `makeup` | Make-up and tattoos, painted over the skin |
| `underwear` | Closest to the skin |
| `top` | Shirts and sweaters |
| `bottom` | Pants and skirts |
| `outfit` | Dresses and suits; replaces top and bottom |
| `outerwear` | Jackets and coats, over the top |
| `socks` | Socks and tights |
| `shoes` | Shoes |
| `hat` | Hats, at head_top |
| `glasses` | Glasses, at face |
| `gloves` | Gloves |

<!-- end -->

**Colours:** a material can bring up to eight colours to choose from, see [Clothes that
bend](../avatar/AttachThings.md#clothes-that-bend). So make the picture of a shirt in light grey,
and it can be every colour.

**Skirts:** two legs cannot carry one. Read about the [four helper
bones](../avatar/Skeleton.md#helpers-for-skirts).

### How heavy may clothes be?

A whole person has 30,000 triangles near by. Our own pieces show what is enough:

| Piece | Triangles |
|---|---|
| T-shirt | 2,300 to 3,400 |
| Shorts | 1,800 to 3,150 |
| Shirt with buttons | 4,500 to 4,600 |
| Flip-flops, both | 950 |

*Counted in the files of our eight people in beach clothes, finest version, 2026-12-12. Small changes since then are not counted.*

Folds belong into the normal map. A button is a disc with 12 sides, and its holes are painted.

## Underwear stays

Every body wears underwear below everything else. It cannot be taken off, and no skin or piece of
clothing removes it.

## How our own clothes are made

They are cut from flat cloth, sewn and dropped by a program, so that the folds are real. [The
wardrobe](../avatar/Wardrobe.md) explains it, and all pieces are free for any use.
