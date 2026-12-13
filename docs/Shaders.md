# What every shader costs

A shader is a small program that the graphics chip runs for every corner of a triangle or for every
pixel. This page says how to find out what each of ours costs, and how to see that a change made one
cheaper.

```sh
cmake --build --preset release --target vw_frame_times
app=build/release/projects/VWFrameTimes/vw_frame_times

tools/performance/shaders.py $app                        # the list, the dearest first
tools/performance/shaders.py $app --keep before.csv      # the same, and keep the numbers
tools/performance/shaders.py $app --before before.csv    # after a change: what is dearer or cheaper now
tools/performance/shaders.py $app --race old/vw_frame_times   # whole pictures of two versions, in turns
tools/performance/shaders.py $app --counts --before before.csv   # counts only: no quiet Mac needed
```

For a race, copy `world.metallib`, `people` and the program from the build folder to another one before the
change.

`--view town` takes only one view. `--turns 100` measures longer and is steadier. Let nothing else use the
graphics chip meanwhile, or the spread grows.

## How it works

The app draws a view as always: the land of the server with far land and 20 people, a crowd of 100, a town, a face 45 cm
away, a shore, the large map. The tool writes down everything the app tells the chip, and then tells
the chip again, many times and with single shaders changed. The app knows nothing of this, so a new
shader in one of these views is in the list by itself.

| Column | |
|---|---|
| `gain` | Milliseconds by which the whole picture gets shorter with one even color in the place of this shader, and without its corners. For a see-through one: without it, as a layer costs time just by being there |
| `share` | That, of the whole picture |
| `alone` | What it costs when nothing else is drawn: its pixels that nothing hides and its corners, each times its price. This can be far more than the gain, as parts work side by side |
| `M seen` | Millions of pixels that nothing hides. Both eyes together have 6.8 |
| `ms/M` | The price of a million pixels: this shader alone, again and again, 30 million pixels at least |
| `+-` | How far the faster half of all turns lies apart. Other programs only make times longer, so each time is the middle of that half |
| `least` | The price of a million pixels in one even color. No shader can get cheaper than that |

Below each view stands how far the sum of all shaders is from the time of the whole picture. Corners and
pixels partly work at the same time, so the two are never equal. The first line also says what the
picture would cost if every pixel had one even color: that is the price of corners, triangles and filling.

The second table comes from the compiler and not from a clock: instructions, how many of them calculate in
full and in half precision, branches, readings from pictures, registers, and bytes that did not fit into
them. Fewer instructions with more registers can be slower. It has every shader of the app, also those that
no view uses, and the test `Performance.EveryShader` fails when one is missing. The way to these counts is
not documented by Apple. It works with the chip of the Mac that runs it, and an M5 Mac has the same family as
the headset with an M5. If a Mac does not tell, all counts are 0. This code is only in the tool, never in an
app.

## In the simulator of the headset

```sh
cmake --preset visionos-simulator
cmake --build --preset visionos-simulator --target vw_frame_times
xcrun simctl boot "Apple Vision Pro"

tools/performance/shaders.py build/visionos-simulator/projects/VWFrameTimes/vw_frame_times --simulator booted
```

It is the same program with the shaders for the simulator, and it draws both eyes as on the Mac. The simulator
draws with the chip of this Mac, so it never says what a headset needs. It is good for three things: to see that
every shader works there, that the app takes the way that you expect, and which of two shaders is the dearer one.

## What these numbers are not

- A Mac is not a headset. Its chip has more cores, no edges that are made coarser, and nothing that puts
  the picture on a display. Shares and ratios carry over, milliseconds do not.
- Each picture waits for the one before, as in a headset. `vw_frame_times` without this option lets them
  overlap, so its times are a little shorter.
- "Seen" counts pixels that pass the test of depth. Of a see-through shape that is every pixel in front of
  solid things, also where it is fully clear. Shadows are drawn only
  where the ground is what one sees, but counted on feet and walls as well.
