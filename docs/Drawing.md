# Drawing the world

How the graphics chip is used, what it costs, and where the drawing code is going. The numbers
are from a Mac with an M5 Max (40 cores) that draws two eyes of 1888 x 1792 pixels with 20 people.
"Calculated" marks what was not measured.

## What a picture costs

| View | Whole | Land | People | Sky | What is left |
|---|---|---|---|---|---|
| Open land | 0.75 ms | 0.29 | 0.31 | 0.05 | 0.15 |
| Far land | 0.90 ms | 0.26 | 0.33 | 0.00 | 0.19, and 0.06 for the far land |
| Crowd | 1.18 ms | 0.42 | 0.60 | 0.15 | 0.23 |

- **Land** costs what its pixels work out. All its corners and triangles cost 0.02 to 0.06 ms.
- **People** cost what their corners hand to their pixels, about half of it. Their triangles are
  small, and for each pixel that is seen 1.6 are worked out. So people have six levels, and the next
  one takes over where a triangle covers a few pixels of the middle of a headset's view. On a
  picture with fewer pixels that is nearer. See [Sizes](avatar/Sizes.md#versions-for-each-distance).
- **A change of level** takes 0.2 s. Both levels are drawn, and each pixel shows one of the two, so
  nothing blends and nothing is missing. At most 6 people change at a time; the others wait. Who
  stands at the border does not go back and forth, as the way back begins a little further on.
- On a headset the chip slows its clock while pictures are in time. On the Mac 2 ms of work read as
  3.4 to 4.9 ms at 90 pictures a second. So a time from a headset is no measure of work: in one visit it was 9.8 ms
  with no late picture and 2.6 ms to spare, in another 8.8 ms with 45 of 100 pictures late. The goal is
  **room**: how many times the picture fits into one frame. It should be 1.5 with 20 people.

## What people can choose

Settings > Graphics has a slider for each kind below. "Automatic" uses the usual step everywhere and
leaves out fine details while many pictures are ready too late. An own choice stays on the device, and nothing
is made plainer in secret: when pictures come late, the app offers one step lower. A step that nobody
could tell from the one before is not there, so there is no slider for things. The numbers of each
step are in `GraphicsChoice`.

Measured with `vw_frame_times -Steps YES` on an M5 Max that did other work as well, so small
differences mean little. "Changed" is how many of 1000 pixels are another color than at the usual step.

| Kind | View | Plainest | Usual | Finer | Changed, plainest and finest |
|---|---|---|---|---|---|
| Ground | Standing on it | 0.52 ms, 217 MB | 0.59 ms, 252 MB | 0.58 ms | 305, 206 |
| Water | A shore | 0.52 ms | 0.55 ms | 0.55 ms | 17, 15 |
| Sky | Only sky | 0.47 ms, 184 MB | 0.49 ms, 205 MB | | 59 |
| Shadows | A town | 0.66 ms | 0.71 ms | | 35 |
| Distance | A crowd | 0.61 ms | 0.72 ms | 0.89 ms | 16, 8 |
| Distance | Far hills | 0.66 ms | 0.76 ms | 1.00 ms | 17, 17 |

## What Compositor Services gives and asks for

- One layered picture for both eyes, a depth picture that must be stored, as the system moves the
  picture with it, and a map that makes the edges of the view coarser. Every pass uses that map.
- Metal 4 is there for headsets with visionOS 26, but not in the simulator. It makes the processor's
  side of drawing cheaper, not the chip's. We would need both ways at once, so we stay with Metal 3.
  All it would give us, one table with everything in it, Metal 3 has as argument buffers.

## The parts

| Part | Exists | Comes |
|---|---|---|
| **Pictures and buffers** | `PictureLibrary`: pictures of one size and format lie in one array, and a small record (shelf, layer) names each. `FrameMemory`: what the processor writes anew for each frame lies in one buffer, and every pass takes a part of it. Three frames are on their way, each with its own | Packs for everything that is placed, with the place and size inside the picture in the record |
| **Scene** | `PieceShape`, `LandScene`, `Crowd` | A list of drawn things: model, place relative to the eye, bounds, pack. The planet's radius is 1440 km, so nothing holds a place from its middle in 32 bits |
| **What is seen** | `ViewBounds` for both eyes, levels by distance | Levels by the size of a triangle in pixels. The horizon for far land |
| **Passes** | One pass for the world, one for what the eyes can choose, small calculations before. The order in the first is below | Each says what it reads and writes. Buffers that the chip writes exist once for each frame on its way |
| **Materials** | Land, people, water, sky, flat things | One more for placed things, with a few variants that are chosen when the app is built |
| **Pace** | Three frames, a semaphore, `SpareTime` | Room as the measure |

### The order in the pass of the world

Solid things first, then shadows on the ground, then what blends. The chip works out only the nearest solid
thing of each pixel, but it has to finish what lies below something that blends, even if a person or house is
drawn over both later. A shadow lies a little nearer to the eye than the ground, so that bumps do not hide it. To
keep it off feet and walls, `GroundMask` notes for each pixel whether the ground is what one sees: every
`DepthUse` that writes depth also writes that note, `Ground` for yes, the others for no, and `OnGround` draws only
where it says yes. The mask lives inside the pass and needs no memory.

Measured with both orders in turns, by chance, on an M5 Max that did other work as well: a town 18 to 20 % faster, a
crowd 2 to 6 %, open land the same. The pictures are equal, but for a few hairs and lashes before the sky, which
it used to paint over.

### Worked out once

What does not change is worked out once and kept.

- **The ground.** Its look lies in nine rings of 1024 x 1024 points around the player, from 8 m to
  2 km wide (`KeptGround`). Walking makes about one tile of 64 x 64 points in a frame. They hold how
  much there is of each kind of ground, and near the player the tiles of 8 m. The pixel adds blades
  and stones, as a picture that is sharp enough for those would need 100 MB for each ring. 49 MB.
- **No line around the player.** Each ring is a little less sharp than the one inside it. The two with tiles
  go over into the next one over a quarter of their width, spot by spot of 3 cm, so no pixel reads twice. Wider
  rings do not: no line is seen there, but spots would be, in the snow of steep mountains. The tiles of 8 m also
  come in four sizes, as ground seen at a low angle has to be read as softly from them as from the textures:
  without those, the sharpness fell by half at one step 7.5 m away. `Drawing.NoLineAroundThePlayer` runs over
  grass, sand and a slope and fails when the sharpness changes by more than 8 % from one 7 % of the way to the next.
  Roads, floors and footprints can be added to the same pictures.
- **Clouds.** How much cloud is where lies in three pictures (`KeptCloudPictures`): the low clouds within 4 km
  with all their details, the low clouds of the whole pattern with the larger ones, and the high clouds. Wind and
  walking only change where the sky reads. Clouds grow and fade slowly, so in each picture one point of 16 or
  64 is made anew, and all of them only when the weather or the place jumps. The sky and its mirror in the sea read
  3 times for each pixel, before it was 9 times. `Drawing.KeptClouds` compares with clouds made at once.
- **Where no rock can be.** When land arrives, `BareRock` looks whether any of it is steep or high enough
  for bare rock. All other land is drawn with a smaller shader, which looks the same (`Drawing.SoftLand`).
  Color, light and weights count with 16 bits, places and distances with 32. The air between land and eye is
  worked out at the corners. Together the pixels of land cost 13 to 22 % less, 15 % on average (Mac, 8 kinds
  of view). What is left is nearly all arithmetic: without any reading of pictures it costs 3 % less.
- **People and houses.** `BodyWorkshop` makes one mesh from all parts, also from what is attached,
  away from the thread that draws. Skin under clothes is left out, all levels are made at once, and one
  draw shows it: each point knows its material, and that its place in a shared pack. The recipe goes
  over the network, and every device makes the body itself and keeps it under the recipe's number.
  Only a look that is still being chosen stays in parts. The old body is shown until the new one is
  ready. Somebody who changed nothing is drawn from the shared model.
- **What hangs on a person,** such as glasses or a hat, is in the same mesh, so it needs no draw of
  its own (`JoinedBody`). It has a bone of its own behind those of the body, which `WornBones` sets in
  every frame from a `Hanging`: a bone, a place and a turn. `Hanging::onto()` takes it to another bone
  without a jump, size 0 hides it, and it may hang on somebody else. None of this makes the mesh
  again. `Wearables` holds what there is to wear; it is empty until there are files for it.
- Pictures of people are **not** baked into one. Colors that are put on in the pixel cost 4 % of what
  people cost, and one set of 2048 x 2048 for each of 200 different people would need 560 MB even
  packed (calculated).

- **The order of triangles.** The chip remembers the last few points that it worked out. People's
  files have their triangles in an order in which 1.53 points are worked out for each triangle;
  `TriangleOrder` sorts them when they are read, and then it is 0.70. People cost 35 to 41 % less, with
  the same picture. What blends keeps its order. Call it for every mesh that does not come from a
  formula.
- **Light of people at the corners.** From 2.5 m on, `PeopleAfar.metal` works out dyes and light of
  people at the corners of their triangles, which are a few pixels large there. The pixel only reads
  the picture and multiplies it by that light, so stripes, seams and eyes stay sharp. Who stands
  nearer, and who fades because they are too near, has light in every pixel as before. Change both
  ways together: `PersonDye.h` and `PersonLight.h` are shared by them.

### Far land

Each tile of far land has 64 blocks, and each block is drawn with cells of 1, 2, 4, 8 or 16 points.

- **Which cells:** the widest that put no hill more than half a pixel away from its place. How wrong each
  width is gets worked out once, when the tile is made. Shores count eight times as much.
- **When:** a block keeps its cells until the player has walked far enough to need others. At most 64 blocks
  are looked at for one picture, and those of a new tile.
- **Colour and light** are read for each pixel from a picture of the tile, so wide cells look like narrow ones.
- **No gaps:** where two blocks with other cells meet, both use only the points that they share. Skirts hang only
  beside finer land and at the end of what has arrived.

`vw_frame_times -CheckFar planet.plan -Pictures folder` compares shore, hills and a mountain with the same land
with all its corners: standing, from 100 m up, and on a way. At most 0.1 of 1000 pixels were more than a pixel off.

### Packs

A thing has a mesh with one set of picture places (uv) and a record: which pack, which layer, where in
it and how large. Things that share a pack are drawn together.

- **Arrays** for all that repeats or is blended at its edges, and for everything of 256 pixels and more.
  All of one size and format lie in one array.
- **Places inside a picture** for small things. A place has sides of 64 to 512 points and begins at a
  multiple of its side, so it stays on whole blocks of ASTC in each halved size. Around the picture
  1/32 of the place repeats its edge, and no side of what a pixel reads may be longer than 1/20 of the
  place. Without that limit the neighbours show from afar, whatever the edge (measured).
- ASTC 8x8 with all halved sizes; slopes in two channels; roughness, shade and the share of metal
  in one picture. One grey pattern for many colors.
- People now use 68 pictures, 15.8 MB, none twice. Only 43 % of that area is on any body. New things
  should use 70 %.

## What we do not do

| Idea | Why not |
|---|---|
| Choosing what to draw on the chip, with indirect draws | A picture has few hundred draws, and triangles outside the view cost almost nothing. Again when there are thousands of placed things |
| Hiding what is behind something, tested before drawing | The chip already skips hidden pixels, and an open land hides little. Again for houses and cities |
| Drawing depth first | The chip does that by itself |
| Splitting the pass, for blur or reflections | Storing and reading color and depth once more is 130 MB a picture, 0.9 ms at full speed on an M5 (calculated) |
| Fewer sizes or kinds of ground in the pixel | Tried: no gain beyond the noise |
| A copy of the ground's code for each size of tiles, chosen in the pixel | Tried: fewer instructions on the way, but 2 to 5 % slower |
| Reading what is the same for a whole person in each pixel | Tried: dearer than handing it over from the corners |

## The order

Each step is raced against what it replaces, in turns, with the pictures compared. `main` can be
played at every step. A step that does not win is not taken.

1. People: fewer bits from corner to pixel.
2. The ground from kept pictures, behind `FramePart::KeptGround`, then without the old way.
3. Placed things: the first kind that has packs, records and the list of drawn things from the start.
4. Levels by the size of triangles, for people and placed things.
5. One ring buffer and the passes' reads and writes, then water, far land and flat things move over.
