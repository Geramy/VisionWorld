# Making it fast

A headset needs a new picture every 11 thousandths of a second, for both eyes. Land, sky, people and
everything that others have built share that time. A light thing can stand in a crowded square. A
heavy one makes the whole square stutter, and stuttering makes people feel ill.

The good news: light things do not look worse. Most of what makes a file heavy is never seen.

## The rules in short

1. Triangles that are too small to see still cost. Make [simpler
   versions](#versions-for-each-distance) for further away.
2. A picture never needs more than one point for each 0.6 mm. [Small things need small
   pictures](#size-of-pictures).
3. Glass is dear. [Keep panes small and few](#see-through-layers).
4. Take the same thing again instead of a new one. [A hundred equal chairs](#the-same-thing-again)
   are one file and one call for drawing.
5. Materials are cheap, [ways of drawing](#materials) are not.

## What to aim for

**These are recommendations and not limits.** They come from simple arithmetic: a square of 32 x 32
m holds 100 things with 50,000 triangles together, so 500 for each on average. The [limits of one
file](Objects.md#limits-of-one-file) are far higher, and nobody should go near them.

| Thing | Triangles, finest version | Simpler versions | Pictures |
|---|---|---|---|
| Chair | 500 to 1,500 | 2 | One of 512 |
| Table | 200 to 800 | 1 or 2 | One of 512 |
| Lamp, vase, tool | 200 to 1,000 | 1 or 2 | One of 512 or less |
| Car | 8,000 to 15,000 | 3 | Two of 1024 |
| House, outside and inside | 5,000 to 15,000 | 3 | Two to four of 1024 that repeat |
| A thing that stands there fifty times | Below 300 | 1 | One of 256, or colours only |
| A person with clothes | 30,000, see [Sizes](../avatar/Sizes.md#versions-for-each-distance) | 5 | See [Sizes](../avatar/Sizes.md) |

A thing that people hold before their eyes may have more than its size suggests. A thing on a roof
needs less.

## Triangles

What counts is not how many there are but **how large each one looks**. The graphics chip works in
small blocks of points. A tiny triangle costs about as much as one of 16 points, and shows less.
This is the same view, always full, cut into smaller and smaller triangles:

<!-- table: cost-of-sizes -->

| Each triangle covers | Triangles for the whole view | Mac, measured | First headset, calculated |
| --- | --- | --- | --- |
| 3,000 points of the display | 1,152 | 0.15 ms | about 1.5 ms |
| 200 points of the display | 16,928 | 0.17 ms | about 1.7 ms |
| 50 points of the display | 67,712 | 0.22 ms | about 2.2 ms |
| 16 points of the display | 211,250 | 0.32 ms | about 3.2 ms |
| 8 points of the display | 423,200 | 0.46 ms | about 4.5 ms |
| 4 points of the display | 845,000 | 0.69 ms | about 6.9 ms |
| 2 points of the display | 1,692,800 | 1.33 ms | about 13 ms |
| 1 point | 3,385,202 | 2.45 ms | about 24 ms |

<!-- end -->

So when the usual triangle covers fewer than 8 points of the display, the app takes the next simpler
version, if your thing has one.

So much one single thing costs, close before you:

<!-- table: cost-of-triangles -->

| One thing near by, with | Mac, measured | First headset, calculated |
| --- | --- | --- |
| 1,000 triangles | 0.04 ms | about 0.4 ms |
| 10,000 triangles | 0.05 ms | about 0.5 ms |
| 50,000 triangles | 0.07 ms | about 0.7 ms |
| 100,000 triangles | 0.09 ms | about 0.9 ms |
| 300,000 triangles | 0.17 ms | about 1.7 ms |
| 1,000,000 triangles | 0.45 ms | about 4.5 ms |

<!-- end -->

[How the headset's times were calculated](#where-the-numbers-come-from). A whole picture has 11 ms,
and the world needs most of it.

Until this distance triangles of a given size are worth having:

<!-- table: triangle-distances -->

| Usual side of a triangle | Up close enough until |
| --- | --- |
| 0.5 cm | 1.6 m |
| 1 cm | 3.2 m |
| 2 cm | 6.4 m |
| 5 cm | 16 m |
| 10 cm | 32 m |
| 25 cm | 80 m |

<!-- end -->

*Calculated from the 8 points at which the app changes versions and 34 points for each degree of view.*

**Rule of thumb:** if a triangle has sides of less than 1 cm, it must be in something that people
look at from nearer than about 3 m.

![Two chairs that look the same, with 572 and with 9,984 triangles](pictures/chair-good-bad.jpg)

| Good | Bad |
|---|---|
| 572 triangles. Flat boards have two triangles, and only the edges are rounded | 9,984 triangles in exactly the same form. Flat boards are cut into pieces for nothing |

**What to do**

- Flat surfaces: as few triangles as their outline needs.
- Round things: 12 sides for a chair leg, 24 for a column, 32 for a wheel that people stand beside.
- Screws, seams, carvings and cloth folds: into the normal map, not into triangles.
- Scans and sculptures have a hundred times too many. Make a simple mesh over them and bake the
  detail into a normal map.
- Shade round and soft things smooth. Where every face is flat, no two triangles share a point, and
  each point is worked out again and again:

<!-- table: cost-of-corners -->

| Triangles | Smooth, points shared | Flat, no point shared |
| --- | --- | --- |
| 100,000 | 0.09 ms | 0.20 ms |
| 300,000 | 0.17 ms | 0.48 ms |
| 1,000,000 | 0.45 ms | 1.46 ms |

<!-- end -->

- Avoid long, thin splinters. They cover few points and cost like others.
- Delete what nobody sees, such as the inside of a drawer that does not open.

**How to check:** in Blender turn on Statistics in the Viewport Overlays menu and look at
"Triangles". The page beside your thing in the app shows the same number.

## Versions for each distance

Nothing helps as much. The same town, drawn in both ways:

<!-- table: measured-things -->

| The same town | Triangles in the whole picture | Time for the things |
| --- | --- | --- |
| Every shape fine up to a fixed distance | 1,327,735 | 0.42 to 0.43 ms |
| Each shape as fine as its size in the view asks for | 612,859 | 0.21 to 0.22 ms |

*A town of 25,600 of our own shapes and 20 people, M5 Max, two eyes of 1888 x 1792 points, 50 calls for drawing in the whole picture, shortest times, 2026-12-12.*

<!-- end -->

And 200 imported things, once with only their finest version and once with simpler ones:

<!-- table: cost-of-versions -->

| 200 things of | Mac, one version | Mac, all versions | Headset, one version | Headset, all versions |
| --- | --- | --- | --- | --- |
| 10,000 triangles each | 0.78 ms | 0.17 ms | about 7.8 ms | about 1.7 ms |
| 100,000 triangles each | 6.85 ms | 0.14 ms | about 68 ms | about 1.4 ms |
| 300,000 triangles each | 20.99 ms | 0.15 ms | about 210 ms | about 1.6 ms |

<!-- end -->

With versions it hardly matters how fine the finest one is. Without them, twenty things of 100,000
triangles already take most of a headset's time, by the same calculation.

The same chair, a hundred times:

<!-- table: cost-of-chairs -->

| 100 chairs of 20,000 triangles | Mac, measured | First headset, calculated |
| --- | --- | --- |
| Only the finest version | 0.80 ms | about 8.0 ms |
| All versions | 0.15 ms | about 1.5 ms |

<!-- end -->


People have six versions. This is what they cost when the whole crowd is further away. A part of
the gain is that they also cover less of the view:

<!-- table: measured-people -->

| The nearest at | Time for all 200 |
| --- | --- |
| 1.5 m | 0.271 ms |
| 14 m | 0.089 ms |
| 41 m | 0.057 ms |

*200 people with the four versions of before, M5 Max, two eyes of 1888 x 1792 points, only people, triangles in their good order, shortest times, 2026-12-13.*

<!-- end -->

[chair.glb](examples/chair.glb) has three versions. The app uses them like this:

<!-- table: versions-of-the-chair -->

| Version | Triangles | Used |
| --- | --- | --- |
| `Chair` | 572 | 0 to 22 m |
| `Chair_LOD1` | 156 | 22 to 43 m |
| `Chair_LOD2` | 72 | from 43 m on |

<!-- end -->

*Calculated in the same way as above.*

**Rule of thumb:** each version has a quarter of the triangles of the one before. Stop when a
version has fewer than 50.

| Good | Bad |
|---|---|
| A car with 12,000, 3,000, 800 and 200 triangles | A car with 12,000 triangles and nothing else: its triangles cost the same at 200 m as at 2 m |

**How to check:** hide all versions but the simplest, and zoom out until the thing is as large as
your thumbnail. If you cannot tell it from the finest one, it is good enough.

Files without versions will get simpler ones from the app by itself. That is **coming**. Your own
will always be taken first, and they look better, because you know what matters.

## Size of pictures

Everything finer than 0.6 mm is thrown away when you import, as nobody can see it from 1 m away. So
look at how long the picture is **on the object**, not at how large the object is:

<!-- table: picture-sizes -->

| How long the picture is on the object | Picture that is enough |
| --- | --- |
| up to 8 cm | 128 x 128 |
| up to 15 cm | 256 x 256 |
| up to 31 cm | 512 x 512 |
| longer | 1024 x 1024, or a smaller one that repeats |

<!-- end -->

And this is what a picture weighs, on the way to others and on their graphics chip:

<!-- table: picture-memory -->

| Picture | In our world, with all smaller sizes | The same unpacked |
| --- | --- | --- |
| 2048 x 2048 | 1.33 MB | 21.3 MB |
| 1024 x 1024 | 0.33 MB | 5.3 MB |
| 512 x 512 | 0.08 MB | 1.3 MB |
| 256 x 256 | 0.02 MB | 0.3 MB |
| 128 x 128 | 0.01 MB | 0.1 MB |

<!-- end -->

Each step up is four times as heavy. A normal map and a picture for roughness and metal weigh as
much again.

**What to do**

- Put several small pictures into one, and fill it well. Empty corners are cut off, but gaps in the
  middle stay.
- Large surfaces such as walls and floors: a small picture that **repeats**. One of 512 that covers
  30 cm is sharp on a wall of any length. One picture of 1024 stretched over a wall of 8 m shows
  points of 8 mm.
- A surface of one colour needs no picture at all. Use a number, or colours at the points.
- Leave out the normal map if nothing is seen of it from 1 m away.
- Draw light and shadow into pictures only where corners are always dark. The sun moves.

**A picture that repeats too often is slow.** The same wall, with the picture repeated more and more
often:

<!-- table: measured-pictures -->

| The picture repeats | Time for the whole view |
| --- | --- |
| 20 times across the view | 0.105 ms |
| 100 times | 0.302 ms |
| 400 times | 0.319 ms |

*The whole view of 3776 x 1792 points filled once, three reads of a picture in each, M5 Max, median, 2026-12-12.*

<!-- end -->

So do not repeat a tile of 5 cm over a whole house. Draw twenty tiles into one picture instead.

| Good | Bad |
|---|---|
| A cup with one picture of 512 | A cup with four pictures of 4096. They become 512 anyway, and you waited for the upload |
| A brick wall with a picture of 1 m of bricks that repeats | A brick wall with its own picture of 8 m |

**How to check:** in Blender look at the object from 1 m away, as large as in life. If you see no
difference with a picture of half the size, take that one.

## See-through layers

Behind something solid nothing has to be drawn. Behind glass everything is drawn, and then the glass
on top, point by point. Three panes behind each other are three times that work. Glass costs by
**how much of the view it covers**, not by its triangles.

<!-- table: cost-of-layers -->

| Layers over the whole view | Opaque | Mask, half of it holes | Blend | Blend on the first headset, calculated |
| --- | --- | --- | --- | --- |
| 1 | 0.16 ms | 0.13 ms | 0.17 ms | about 1.7 ms |
| 2 | 0.17 ms | 0.24 ms | 0.37 ms | about 3.7 ms |
| 4 | 0.18 ms | 0.36 ms | 0.77 ms | about 7.7 ms |
| 8 | 0.19 ms | 0.59 ms | 1.57 ms | about 16 ms |

<!-- end -->

A second opaque layer costs nearly nothing, because it is hidden. A second pane costs as much as the
first. "Mask" lies between.

**What to do**

- Windows of a house that nobody looks through: opaque, dark and shiny. They look like glass by day.
- Leaves: "Mask", not "Blend". Cut the shape out roughly with triangles, so that little empty
  picture is left around it.
- One pane instead of two. A bottle needs no inner side.
- Smoke and light beams made from many see-through sheets: better not.

| Good | Bad |
|---|---|
| A shop window of one pane, and everything else of the shop opaque | A glass house with double panes, seen from inside: many layers over the whole view |

**How to check:** stand where people will stand and count the panes on the line from your eye. More
than two are too many.

## Materials

In many engines each material costs a call for drawing of its own. In ours it does not: all
materials of a thing lie in one list, and each point knows its number. What costs is a new **way of
drawing**. There are three: opaque, mask and blend, each with one or two sides. So a thing needs
between one and six calls for drawing, whether it has two materials or two hundred.

<!-- table: cost-of-materials -->

| One thing over the whole view, with | Mac, measured |
| --- | --- |
| 1 material | 0.17 ms |
| 256 materials | 0.17 ms |
| 1 page of pictures | 0.18 ms |
| 32 pages of pictures | 0.18 ms |
| 32 pages, and normal maps | 0.24 ms |

<!-- end -->

Pages of pictures cost memory, but no time. Normal maps cost a little time wherever they are seen.

**What to do:** use as many colours as you like. But do not set one thing "Blend" or "Double Sided"
by habit, when only its window needs it.

## The same thing again

Equal things are drawn together, in one go. The town above has 25,600 things in five shapes, and the
whole picture with land, sky and people takes 50 calls for drawing. Equal files are also sent and
kept only once.

| Good | Bad |
|---|---|
| One chair, imported once, placed 40 times | 40 imports of the chair, each saved again with another name inside |
| A row of houses from one house in three sizes | The whole street as one file: it is always drawn whole, even when you see only a corner |

**Rule of thumb:** one file is one thing that people would carry, move or count as one. Cut very
large things into pieces of up to about 30 m, so that what is behind you can be left out.

## What we do for you

You need not think about these:

- **Order of triangles.** The chip remembers the last points that it worked out. People are sorted
  for that when they are loaded, and it saves more than a third of their cost. The same is coming
  for imported things.
- **Cutting and packing pictures.** Only the part that you use is kept, and small pictures share a
  page.
- **Smaller sizes of each picture** for further away.
- **Blend becomes mask, mask becomes opaque,** where it looks the same.
- **Leaving out** what is outside the view, or too small to be seen.

## Where the numbers come from

**Measured:** all times of the Mac, with an M5 Max and our own programs. They are for both eyes and
only for the thing itself, without land and sky.

**Calculated:** the times of the first headset, with an M2. We have not measured one. They are ten
times those of the Mac, and the truth may lie anywhere between five and fourteen times. So use them
to compare, not as exact times. One visit with such a headset would settle it: the place of our
[other headset times](../../tools/performance/baseline/headset.csv), with and without one ball of
300,000 triangles at 1.5 m.

How we measure is in [Keeping the app fast](../Performance.md) and [Drawing the
world](../Drawing.md). The tables on this page are made from the code and from our lists of
measurements, and a test fails when they no longer agree.
