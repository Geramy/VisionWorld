# Make an object

| | |
|---|---|
| Our five shapes, placed and painted by hand | **Works today** |
| Looking at your own `.glb` in the world, in its true size, before anybody else sees it | **Works today** |
| Bringing it into the world, where everybody sees it. A model of up to 50,000 triangles can be placed | **Works from the version of 13 December 2026** |
| Simpler versions made by the app, glow from a picture | **Coming** |
| True shape for walking into it, movement, other formats than `.glb` | **Coming later** |

## Our own shapes

Press the hammer in the row of buttons and pick one. You can move, turn, size and paint it, and
choose its material: stone, wood, metal, glass, rubber, ice or cloth. Many things need nothing else.
A wall is a box, and there is no lighter wall.

<!-- table: own-shapes -->

| Shape | Triangles |
| --- | --- |
| box | 12 |
| ball | 960 |
| cylinder | 128 |
| cone | 64 |
| ramp | 8 |

<!-- end -->

## Your own object, step by step

These steps are for Blender. Other programs work as well, if they save glTF 2.0 as `.glb`.

1. **Set the size.** Blender's units are metres. Make a chair 0.9 m high, not 90.
2. **Model it.** Leave out what nobody sees: the inside of a closed box, the screws on the back, the
   underside of a carpet.
3. **Lay the pictures on it** (UV). All pictures of one material have to use the same UV map.
4. **Give it a material:** the Principled BSDF shader, with plain numbers or pictures connected
   straight to it. [Materials](#materials) has what arrives in the world.
5. **Make simpler versions** for further away. [How](#versions-for-further-away).
6. **Apply everything:** select all, then Object > Apply > All Transforms.
7. **Save it:** File > Export > glTF 2.0, format "glTF Binary (.glb)". Leave "Compression" off, and
   turn "Animation" off.
8. **Look at it.** In the app open Inventory > Things > Import, or open the file from the Files app.
   It stands in front of you in its true size. Walk around it and read the advice on the page beside
   it.

Want to see a finished one first? [chair.glb](examples/chair.glb) was made exactly like this: one
material, one picture, three versions. You may use it for anything.

![The same chair three times, with its triangles: 572, 156 and 72](pictures/chair-versions.jpg)

## Size, middle and direction

- **Units:** one unit in the file is one metre. If your thing would be larger than 100 m or smaller
  than 1 cm, the app guesses another unit, such as millimetres, and asks whether the size is right.
- **Up:** y in the file. Blender turns z into y by itself when it exports.
- **Front:** make it look along Blender's -y. That is +z in the file, as with people.
- **Origin:** it does not matter. The app puts a box around your thing and stands it on its lowest
  point. So delete stray points far away, which make the box large.
- **In the world** a thing can be made larger or smaller, but never stretched.

## Walking into it

For somebody who walks into it, an imported thing is **the box around it**. Nobody walks under your
table or through your arch yet. Until that comes, build an arch from several files, or from our own
shapes: two pillars and a beam.

## Materials

| In your file | In the world |
|---|---|
| Base color, as a number or a picture | Yes |
| Colours of the points (`COLOR_0`) | Yes, they multiply the base colour |
| Metal and roughness, as numbers or in one picture | Yes |
| Normal map | Yes. The OpenGL kind, where green points up, as glTF says |
| Shade in corners (occlusion) | Yes, if the picture uses the same UV map |
| Glow (emission) as one colour | Yes. The thing looks bright, but lights nothing around it |
| Glow from a picture | Not yet. The material then does not glow at all |
| Alpha mode "Opaque" | Yes, the lightest |
| Alpha mode "Mask", for leaves and fences | Yes: each point is there or not |
| Alpha mode "Blend", for glass | Yes. [It costs the most](Fast.md#see-through-layers) |
| Two sides ("Double Sided") | Yes. Use it for leaves and paper, not for closed things |
| A second UV map for single pictures | No. Such a picture is left out |
| Clearcoat, sheen, refraction and other extras | Left out, without harm |
| Bones and movements | Left out. The thing stands as it is in the file |

**Colour pictures** are sRGB, as every painting program saves them. Normal, roughness, metal and
shade pictures are numbers and not colours: in Blender set their Color Space to "Non-Color".

Pictures are `.png` or `.jpg` inside the file. A picture in a file beside it is missing in the
world.

## See-through things

Use "Blend" only for the pane itself and give it a material of its own, so that the frame stays
solid. Panes do not know which of them is in front: two panes right behind each other may show in
the wrong order. One pane with two sides is better than two.

If a picture has no soft edges, the app turns "Blend" into "Mask" by itself, and "Mask" into
"Opaque" where nothing is cut out. You lose nothing by that.

## Versions for further away

A chair at the other end of the square covers a few points of the display. It needs no bevels there.
Put simpler versions into the same file, as meshes of their own in the same place:

| Name of the mesh | What it is |
|---|---|
| `Chair`, `Legs`, any name | The finest version. All meshes without an ending belong to it |
| `Chair_LOD1` | About a quarter of the triangles |
| `Chair_LOD2` | A quarter of that again, and so on, up to `_LOD5` |

Each version is the **whole** thing, not only a part. Use the same materials in all of them. In
Blender: copy the object, add a Decimate modifier, apply it, and add `_LOD1` to the name of the
object. For a chair or a house it is even better to build the simple version from a few boxes.

The app chooses by itself, by [how large the triangles look](Fast.md#triangles). Without these
versions your thing is drawn with all its triangles even from far away.

## What happens when you import it

1. Your device reads the file. Only you see the thing so far, and nothing has left your device.
2. When you press "Finish import", the device packs it: each picture is cut to the part that your
   thing uses and made as large as anybody can see, and small pictures are laid side by side on a
   few pages. The `.glb` itself is not sent, so keep it.
3. The server checks the packed file again, number by number.
4. The thing lies in your inventory. You can place it as often as you like: a hundred equal chairs
   are sent and kept only once.
5. Who comes near gets the file once and keeps it. Until it is there they see a box of the same
   size.

Where you may place it is the owner of the land's to say; see [Things on
land](../Things.md#who-may). What happens to the file in detail, and how it is kept, is in [Things
from files](../Imports.md).

## Limits of one file

These are walls, not goals. A good chair is a hundred times lighter; [Making it
fast](Fast.md#what-to-aim-for) has what to aim for.

<!-- table: limits-of-a-file -->

| One file | At most |
| --- | --- |
| Triangles of the finest version, to be placed in the world | 50,000 |
| Shape, after packing | 12 MB |
| Pages of pictures, after packing | 32, each up to 1 MB |
| Materials | 256 |
| Longest side when it is imported | 1 cm to 100 m |
| Longest side when it stands in the world | 64 m |
| The .glb that the app opens | 256 MB, pictures of 8,192 points a side |

<!-- end -->

So that everybody can see a place smoothly, the land has a limit as well. All things on a square
share it, so one model of 50,000 triangles fills a square alone:

<!-- table: square-of-land -->

| On each square of 32 x 32 m | At most |
| --- | --- |
| Things | 100 |
| Triangles, the finest version of each thing | 50,000 |

<!-- end -->

Larger models can be allowed once the app makes simpler versions by itself. There is no limit on how
many things you bring, in a day or in all.

## If the app refuses the file

| It says | Do this |
|---|---|
| This kind of file cannot be read | Save it as glTF 2.0, "glTF Binary (.glb)" |
| The model needs other files | Choose `.glb` and not `.gltf` with files beside it |
| The model is compressed | Turn "Compression" off when you export. Draco and Meshopt are not read |
| The model has too many triangles | [Make it lighter](Fast.md#triangles) |
| Too detailed to be placed | Give it 50,000 triangles or fewer. [How](Fast.md#triangles) |
| Its pictures fill too many pages | Use fewer or smaller pictures, or [one that repeats](Fast.md#size-of-pictures) |
| A picture of the model is too large | Make the picture smaller. More than 1024 points cannot be seen yet |
| Some of its pictures are missing | Put the pictures into the file. Pictures as KTX2 are not read |
| It is larger than 100 m | Press the button with the right unit |

On a computer you can check without the app: `vw_check_model my_chair.glb`, see [Scanning
things](../Scanning.md#checking-a-model-from-elsewhere).

## Other formats

Only `.glb` today. Every usual 3D program can save it, and Blender can open nearly everything else
first: FBX, OBJ, STL and USD.
