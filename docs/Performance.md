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

## What the numbers say about a headset

- **Instructions** of the processor follow its time there. Land that took twice as many on the Mac
  raised the time for drawing on the headset from 0.9 to 1.5 ms.
- **Draws, triangles and bytes** are the same on both.
- **Times of the graphics chip** on a Mac do not carry over. A change may gain much there and
  nothing on a headset. `vw_frame_times -Check` finds views that got slower; whether something
  got faster only a headset tells.
- **Nothing here** shows what is seen while walking: at each view of the route the player stands still.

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
