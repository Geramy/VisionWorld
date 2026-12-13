# Keeping the app fast

A headset needs a new picture every 11 ms. One visit with a headset was measured piece by piece,
and every later version is compared with it on a Mac, so that nobody has to put one on for that.

| In `tools/performance/baseline` | Holds |
|---|---|
| `headset.csv` | Times of one visit on a headset, for the whole picture and with parts left out |
| `headset-route.csv` | The route of that same version, counted on a Mac |
| `route.csv` | What each view of the route asks of both chips, counted on a Mac |
| `moving.csv` | What moving the world on by one picture asks of the processor, without drawing and without other people, counted on a Mac |
| `app.csv` | What one picture costs the whole app in a simulator |
| `models.csv` | What imported models cost a Mac, by triangles, versions, layers, materials and pages. Its last column, for a headset, is calculated |

## Compare

```sh
cmake --build --preset release --target vw_frame_times vw_moving_work
tools/performance/check.py --route build/release/projects/VWFrameTimes/vw_frame_times \
    --moving build/release/projects/VWFrameTimes/vw_moving_work
```

It says nothing when all is well. Otherwise it names the views that ask for more, and what landed
since. It counts instructions, draws, triangles and bytes and no times, so the Mac may be busy.
The columns with `+-%` say how far the counts of one version lay apart when the baseline was made.
More than that is too much, and so is a single draw more. What is worse has to be so in three runs.

`vw_moving_work` moves the app's world on without a server: the player stands and walks, on open land
and in a town of 25,600 things. It counts one thread only, so its numbers are the same in each run.

With `--simulator <id>` it also counts a visit of three quarters of a minute with the installed app, built
as `RelWithDebInfo`. That finds work outside the drawing, such as settings read too often.

Which shader costs what, and whether one got cheaper: [What every shader costs](Shaders.md).

## As a headset draws

`vw_frame_times` draws every place of the view equally fine, 6.77 million pixels for both eyes. A headset
draws 8.13 million and puts most of them in the middle: 32 for a degree straight ahead, 11 to 13 at 34 degrees
to the side. With `-AsHeadset YES` the tool does the same, with every other option:

```sh
vw_frame_times -AsHeadset YES -EachShader YES -View crowd
```

Show every win in this view: people straight ahead have far more pixels there. The even view stays for the
Mac and phones. The numbers come from the `startup.log` of a headset with an M5; `HeadsetEyes` says
which of them are guessed. Pictures saved with it look bent, as the one that a headset draws into does.

## Is it faster?

A change that shall save time of the graphics chip counts when whole pictures of both versions say so:

```sh
cp -R build/release/projects/VWFrameTimes old      # before the change
cmake --build --preset release --target vw_frame_times
tools/performance/race.py build/release/projects/VWFrameTimes/vw_frame_times old/vw_frame_times
```

Both take turns for 8 rounds, about 4 minutes. They draw as a headset does: its view, and 90 pictures a second.
Other work fills most of the time between them, or the large chip of a Mac would rest and fall to a low speed, at
which other things are dear. `--view town crowd` takes other views.

A change is **sure** when chance alone would give such a row of rounds less than once in a hundred times. With
8 rounds, all of them have to agree.

After each picture the chip does a fixed piece of work, and all times are given as if that took 0.12 ms, as on an
M5 Max at full speed. So they can be compared with each other, also from day to day on the same kind of chip.

## Corners or pixels

The whole time of the graphics chip does not say what limits it. So `startup.log` also has, for every minute
and for both passes, how long it worked on the corners and on the pixels:

```
Of the graphics chip's time, half and 95%: corners of the world ... ms, its pixels ... ms, ...
```

Pixels need less when shaders get shorter, corners when there are fewer triangles. The two may overlap, so they
do not add up to the whole. A simulator cannot measure it.

## Heavy loads

How the world feels where much stands and many are: a town of 25,600 things, alone, with 100 people, and with 20
imported models and 40 painted skins, while one stands, walks at 6 m/s, turns by 180 degrees a second, or
arrives. The same town on a server with 20, 100 and 256 bots.

```sh
cmake --build --preset release --target vw_heavy_loads vw_trusting_server vw_bot
tools/performance/heavy_loads.py drawing --save before.csv      # counts; the Mac may be busy
tools/performance/heavy_loads.py drawing --against before.csv   # after the change
tools/performance/heavy_loads.py times                          # milliseconds; only on a quiet Mac
tools/performance/heavy_loads.py server --planet assets-built/planet
```

`vw_heavy_loads -Pictures folder` keeps a picture of each. "With a new square" is the picture in which 128 m
of the town come in. The server's table says how long its steps took, its memory, and how long the things took to
reach everybody. It runs on Linux, too. Nothing here passes or fails: compare two versions.

## Where the memory goes

`vw_visit` makes the visit of the Mac app without a window: server, land, people, map and signs, all but
the pages. It lists the pictures and buffers for the graphics chip by their labels, the largest first.

```sh
cmake --build --preset release --target vw_trusting_server vw_bot vw_visit
build/release/projects/VWBot/vw_trusting_server --planet assets-built/planet &
build/release/projects/VWBot/vw_bot --count 20 --seconds 0 &
build/release/projects/VWScreen/vw_visit -ServerAddress 127.0.0.1:7777 -TestPerson Ada -Seconds 120
```

`-LookLeft 90 -LookUp 10` looks that way. `-Walk YES` walks to other land, `-Visits 3` leaves and enters again, `-Picture end` keeps a picture.
While it runs, `footprint <process>` names what the list does not: the graphics driver's own memory. On an M5
Max that is 200 MB for a single triangle and 350 MB for a million, and it goes when nothing is drawn. Give
every new picture and buffer a label, or it stands there only with its size.

## What the numbers say about a headset

- **Instructions** of the processor follow its time there. Land that took twice as many on the Mac
  raised the time for drawing on the headset from 0.9 to 1.5 ms.
- **Draws, triangles and bytes** are the same on both.
- **Times of the graphics chip** on a Mac do not carry over. A change may gain much there and
  nothing on a headset. `vw_frame_times -Check` finds views that got slower; whether something
  got faster only a headset tells.
- **Almost nothing here** shows what is seen while walking: at each view of the route the player stands still.
  Only "walking in a town" of `route.csv` counts somebody who walks and turns, because things keep much from
  picture to picture: each block of 64 keeps its shadows and what is drawn of it, and knows how far the player
  may go before that changes.

## Make a new baseline

When a version asks for more on purpose, or after a new Xcode or macOS, as compilers count too:

```sh
tools/performance/check.py --renew --route build/release/projects/VWFrameTimes/vw_frame_times \
    --moving build/release/projects/VWFrameTimes/vw_moving_work
```

It runs five times and writes the counts, their spread and the commit. Commit the file together
with a word on why it changed. Build with the same `VW_PEOPLE_DIR` as before, as other people
have other triangles.

`headset.csv` comes from a visit with `-MeasureFrames YES`; see [Launch arguments and checks](LaunchArguments.md).
Two rounds tell how much the times of one version differ. In the first run the share of late
pictures went from 26 to 15 % from one round to the next, with nothing changed.
