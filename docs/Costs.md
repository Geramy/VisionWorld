# What each feature costs

Every feature has a price on four accounts, and it is written here before the feature is merged:

| Account | What it is | Where we must stay |
|---|---|---|
| **CPU** | Time of the processor for one picture, or for one step of the server | 11.1 ms for a picture with all that is in it; a server step of 33 ms |
| **GPU** | Time of the graphics chip for one picture, both eyes | 11.1 ms, better 8 |
| **RAM** | Memory of the program | As little as it can be; say it for one and for many |
| **VRAM** | Memory for pictures, shapes and buffers on the chip | On Apple chips it is the same memory, but count it apart |

What goes over the network, and what it costs for each further person, is part of it where it applies.

**How to read the numbers.** *Mac* is an M5 Max, *headset* an Apple Vision Pro with M5. Times of the
two do not compare. The server ran on two cores of a Ryzen AI Max+ 395 under Linux, with bots on others and over
the network of the machine itself; `vw_server` says at its end how long its steps took. "—" means that it costs nothing there. **"Not measured" is a gap, not a zero**: whoever
measures it puts the number here.

## The whole picture, on a headset

One visit on 13 December 2026 with 21 others around, the middle of two minutes: no picture missed.

| Part | CPU | GPU |
|---|---|---|
| Everything | 1.3 to 1.4 ms, 95 % below 1.9 | 8.6 to 8.7 ms, 95 % below 9.5 |
| Moving the world | 0.18 ms | — |
| Finding the head | 0.26 ms | — |
| Own body | 0.06 ms | Not measured |
| Drawing | 0.6 to 0.7 ms | In the sum above |
| Handing over to the system | 0.11 ms | — |

The round planet and the town raised moving the world to 0.3 to 0.42 ms in the next visit. What was
done since is counted on a Mac, in instructions, which follow the time of a headset well:

| Moving the world, one picture, nobody else there | On 13 December, before | Now |
|---|---|---|
| Standing on open land | 236 thousand | 17 thousand |
| Walking on open land | 242 thousand | 19 thousand |
| Standing in a town of 25,600 things | 263 thousand | 42 thousand |
| Walking in that town | 274 thousand | 46 thousand |

## Features

| Feature | CPU | GPU (Mac) | RAM | VRAM |
|---|---|---|---|---|
| Ground, sky, people together | See above | 0.75 ms open land, 1.18 ms in a crowd. Parts: [Drawing](Drawing.md) | Not measured | 49 MB for the fine ground |
| Land alone, with far land | Not measured | 0.22 ms open land, 0.31 hills, 0.35 only ground in view, all its corners included; 0.26, 0.40 and 0.42 before the smaller shaders. Ten rounds in turns, shortest times, up to 7 % noise | — | 49 MB, as above |
| Far land with as few corners as it needs | Walking in a town, counted: the worst picture takes 1.6 million instructions and took 4.7; the middle one takes 0.89 million and took 0.86 | Corners of one view on the real planet: 128 to 503 thousand, and 238 to 773 before. Shore, hills and mountain, four directions each. No time measured | 2 KB for each tile in view | 133 KB for each tile, and 200 KB before |
| No line in the ground around the player | Nothing: the same count of instructions | The land takes about 2 to 3 % more where the ground is kept. Measured on a Mac in two races of 16 rounds, average of 7 views: 2.3 % with up to 9 % noise, and 3.2 % with up to 3.3 % noise against a version close to the old one | — | 3 MB, calculated, in the 49 MB above |
| The ground under the feet of 20 people, on land of the server | The whole view takes 0.16 million instructions less since the way to the land is worked out once for each 8 m (1.03 to 0.87 million, counted on a Mac). What is left for the ground was not counted alone | — | 20 KB | — |
| Eight people with two sets of clothes | Sorting once at the start: 0.17 s | In the crowd above | Not measured | 66 MB, and 100 MB with the fine pictures |
| People in six versions instead of four | Counted on a Mac, for a picture. One person near by: 246 to 244 thousand instructions. 20 people: 1,070 to 1,049. 100: 4,332 to 4,481, as more draws are needed, 62 to 91 | Triangles of the whole view with 1 person 165 thousand as before, with 20 people 335 to 231, with 100 543 to 356. No time given: it was not measured on a quiet machine | The most for the tool with all 16 read: 773 to 779 MB before, 778 to 781 after (two runs each) | Files: bodies 25.8 to 28.1 MB, forms for sliders 37.8 to 42.6, pictures 72.4 to 85.8, as the finest pictures of more clothes are seen from 2.5 m on |
| Starting each picture 1.5 ms early, headset only | Not measured | 0.9 ms more on the headset; in the last four visits that tried both 0.1 to 0.3 % of the pictures were late, without it 4 to 30 %. In two visits before, with a heavier version, it did not help (35 and 28 %, without it 20 and 33 %) | — | — |
| Time stamps of both passes, for the log | 0.007 ms beside the drawing | 0.000 ms, 600 pictures with and 600 without in turns | Under 1 MB, calculated | Under 1 MB, calculated |
| Shadows of people and things | Not measured | Town 0.79 to 0.83 ms before they came after all solid things, 0.64 to 0.68 ms since; without any shadow 0.59 to 0.65 ms | — | 0: their mask lives inside the pass |
| Pores on faces | — | Two people at 0.6 m: 0.454 ms with and without. They are left out only while more than 15 of 100 pictures are ready too late | — | — |
| Wearing a skin you painted | Once when you choose it, beside the drawing: 0.6 to 0.9 s for a picture of 2048, 1.0 to 1.5 s for the largest one (8192, 60 MB); 0.02 to 0.03 s to put it on. Three runs each on a busy Mac. Nothing is made for people without one | Not measured | While it is made, at most 280 MB more with a picture of 2048 and 350 MB with the largest, graphics memory included | 3.1 MB for each skin, with a few small pictures for far away that are not counted. The same 3.1 MB on disk |
| Seeing the painted skin of somebody else | As for your own, without choosing: 0.02 to 0.03 s once for each person, beside the drawing. Only the nearest 40 people wear one | Not measured | Not measured | 3.1 MB for each skin in view, and the same once over the network, then from the disk |
| A view that glides over bumps | Walking: in the numbers above. It keeps the heights around the player, so whoever stands asks for none | — | 4 KB | — |
| A town of 25,600 placed things | 0.38 million instructions for each picture, standing or walking, counted on a Mac (1.9 million before each block of 64 things kept its shadows and what is drawn of it) | 0.21 ms, as fine as their size in the view asks for | 12 bytes for each thing to keep what is drawn of it; the rest not measured | Not measured |
| The small town that a tool builds, 2,735 things | 0.56 million instructions for each picture on its square, 0.43 million on open land; with 20 people 1.23 and 1.09 million; counted on a Mac | Not measured | Server 97 MB without it and 114 MB with it, one and two runs on Linux; the app's share not measured | Not measured |
| Shadows of things in that town, 692 of them in view | Since each block of 64 things keeps its shadows, the whole view of the town takes 0.72 million instructions less (2.93 to 2.22 million, counted on a Mac). What is left for shadows was not counted alone | 0.05 ms | Not measured | 112 bytes for each thing |
| Settings > Graphics, on Automatic | The same instructions as before, within 1 % | The same pictures as before | Not measured | 32 bytes a picture |
| The same, every slider at its end | Not measured | From 0.11 ms less to 0.25 ms more for each slider: [Drawing](Drawing.md) | Not measured | Soft ground 35 MB less, soft sky 20 MB less; pictures of eight people 22, 43 or 75 MB |
| Clouds in the sky and in the sea | Not measured; one small pass more with three dispatches | The sky 171 instructions and 3 readings for a pixel, before 396 and 9. Open land 0.641 to 0.624 ms, a face 0.711 to 0.628, a shore 0.728 to 0.643. Five rounds in turns; the other order of drawing is in these too, but open land did not gain by it | — | 13 MB, before 23 (calculated) |
| Dark edges of the view while you move | Nothing is drawn while you stand | 5.0 million pixels with 20 instructions, before 6.8 million with 42. Alone 0.004 ms, before 0.02 | — | — |
| Soft spots below people | — | 54 instructions for a pixel, before 71, and only where the ground gets darker. Open land with 20 people 0.685 to 0.676 ms, within the spread; a town 0.988 to 0.968 | — | — |
| People from a few metres on | — | 1070 instructions for a corner, before 1542. Open land with 20 people 0.676 to 0.670 ms, a crowd not measured alone | — | — |
| One imported model, near | 0.0008 ms | 0.05 ms with 10,000 triangles, 0.17 with 300,000. All: [Making it fast](create/Fast.md) | Not measured | 0.7 MB for each page of 1024, 2.8 MB for 2048 |
| Voice, direct or through the server | Not measured | — | Not measured | — |
| Pages and the large map come in front of the head | One comparison of angles ten times a second for a page, once a picture for the open map. Time not measured | — | A few numbers | — |
| Coming back after sleep | Once at waking: one greeting more for each device in the tunnel when the first one is lost (148 bytes to each address of a device, 92 back). While playing one look at the clock 60 times a second. Time not measured | — | A few numbers | — |
| Waypoints, map, menus, welcome | Not measured | Not measured | Not measured | Not measured |
| Game controller on a screen | Right-stick look on an M3 Max, before and after: 102 to 108 instructions at rest, 104 to 110 with both axes pushed 80 %. Five runs of one million updates at a simulated 60 Hz in a 1280 × 720 point view, counted in an optimized loop. Binding the buttons at startup was not timed | No drawing calls in either input path | ScreenEye stayed at 36 bytes. Button handlers and whole-app memory not measured | No graphics resources in either input path |
| Turning with a controller on Vision Pro | On an M3 Max, 5,489 to 5,479 instructions at rest and 5,525 to 6,033 with the right stick held fully sideways. Medians of five runs of one million simulated 90 Hz updates including the movement update while standing on flat ground. Hardware polling and drawing excluded | No drawing calls in either turn path. Headset GPU time not measured | WalkInput stayed at 28 bytes, the test's Walker at 4,216, and StickControls went from 3 to 2. Whole-app memory not measured | No graphics resources added |
| Choosing movement input on a screen | Controller, keys and touch compared on an M3 Max: 169 to 230 instructions at rest and 190 to 252 at full stick, before and after the running toggle and source tracking. Medians of five optimized runs of one million reads, excluding hardware polling and walking | No drawing in input selection | WalkInput stayed at 28 bytes. Whole-app memory not measured | No graphics resources in input selection |
| Controller commands for menus and the toolbar | On an M3 Max, 2 instructions per empty loop, 9 when checking the command queue, 25 when posting and taking one command on the same thread. Medians of five optimized runs of one million iterations. Rendering and input delivery excluded | Menu highlighting uses SwiftUI and existing in-world button drawing. GPU time not measured | MenuLink grew from 184 to 328 bytes, SideMenu from 184 to 200, OptionsDesk from 1,688 to 1,704. SwiftUI and whole-app memory not measured | No new texture or mesh. SwiftUI allocation not measured |
| Second controller jump | Server height check on an M3 Max grew from 26 to 44 instructions for standing and 65 to 81 for an ordinary airborne report. Medians of five optimized runs of one million accepted checks, excluding network and physics. Ordinary movement remains 48 bytes on the wire. The second arc uses 56 bytes per movement report | No new drawing commands in movement validation | On arm64, server Footing grew from 24 to 32 bytes per player and client WorldStance from 32 to 48. Walker stayed at 4,216 bytes. Whole-app memory not measured | No graphics allocation in movement validation |
| Typing on the phone | Not measured | — | Not measured | — |
| 24 bots at the start: 16 show every person in both sets of clothes, 8 walk | Not measured | Not measured | Not measured | Not measured. On the network, calculated from a run of one minute: 47 kB/s to each player who stands among them |
| Choosing who hears of whom, server | 100 people: 0.16 ms a step for places and 0.10 for hands; 256 people: 0.50 and 0.23, before 1.6 and 1.4 with the sending in it | — | About 4 KB for each person, calculated | — |
| Round planet, server, people in one place | A step in the middle: 20 people 0.08 ms, 100 people 0.54, 256 people 1.5; before 0.25, 1.4 and 4.2. Half of them standing costs the same. 95 % below 2.4 ms with 256 people. Sending what 100 and 256 people are told takes about 0.4 and 0.9 ms more, in a thread beside it | — | 110 MB with 100 people, 125 with 256, for 2 s of the start 225; before 414. 131 MB while 100 people travel. Without a plan 18 MB | — |
| Stationary Lemon Bot | Reuses avatar updates and draws one batch per contiguous group of bots. Time pending | Calculated for one and twenty bots, before 0 robot triangles, after 84 and 1,680. Each name plate adds two triangles. GPU time pending | One server session without a connection per bot. Footprint pending | Reuses avatar and name textures and buffers. Calculated Metal uniform data per frame is 144 bytes for one visible bot and tag (64 + 80), or 2,880 bytes for twenty, before alignment. Total footprint pending |
| Private Lemon Bot voice | Time per frame pending | No new drawing pass for speech. GPU time pending | Calculated extra microphone ring capacity 64 KiB per voice link, plus a transient recording and text while speaking. Footprint pending | Footprint pending |
| Places and hands of others, on the line | 20 people, half of them standing: 44 KB/s for each, before 62, with the land of the first seconds in it. 100 people who walk: 88 KB/s, as before | — | — | — |
| Physics: heaps, water, carried things | Not measured here | — | Not measured | Not measured |
| Loose things on the server, in the world (20 people, 200 things kept moving, one thread) | physics for a tick median 0.089 ms, 95 % 0.107, worst 0.314; news for all median 0.080 ms, 95 % 0.104, worst 0.256. Measured, `vw_loose_cost 20 200` | — | 11.5 kB/s for each person, 1 % of it held things | — |
| Device loose physics, physical/phantom placed things, and draggable options board | server: median 0.077 ms (95 % 0.088, worst 0.289), news median 0.070 ms (`vw_loose_cost 20 200`, Mac Release); device: 0.003 / 0.023 / 0.123 ms for 1 / 50 / 300 things (`vw_physics_near`, Mac Release); idle 0 ms | reuses `ThingPass` & `OptionsPass` (0 extra passes; GPU not measured on headset) | 4.7 MB server peak footprint (`vw_loose_cost`), 3.4 MB device peak (`vw_physics_near`); 11.5 kB/s per person | 0 extra textures/buffers (reuses `ThingMeshes` & `FrameMemory`, calculated) |
| Server-side Luau scripting (`VWScripting`, 1 / 100 active `loop(dt)` scripts, 1800 ticks, arm64 CodeGen) | 1 script: median 0.000084 ms (95 % 0.000292, worst 0.0049); 100 scripts: median 0.0255 ms (95 % 0.0725, worst 0.710); idle 0 ms. Measured, `vw_script_cost` (Mac Release) | — (server-only) | 383 kB VM RAM/script (38.3 MB for 100 scripts, 50.3 MB process peak footprint, measured) | — (server-only) |
| Constrained hand-control joints (`JointControl`) + helicopter aerodynamics (`Rotorcraft`), 1 / 100 craft | 1 craft+joint: < 0.00005 ms (95 % 0.000042, worst 0.000292); 100 craft+joints: median 0.0025 ms (95 % 0.0026, worst 0.0035), 2000 steps (Mac Release, `-O2`) | — (CPU physics) | 72 bytes/joint + 32 bytes/rotorcraft (zero heap allocation per step) | — |
| Map zoom buttons (`+`/`-`, 150 m–64 km) and far land waypoints (up to 48 lands) | Negligible: linear sort of <= 48 city points when map is open (not timed alone) | Reuses `MapDiscPass` instanced mark draw (<= 244 marks <= 4 kB Metal vertex bytes; 0 extra passes; not timed on headset) | <= 4 kB mark buffer (existing) | 0 extra textures/buffers (reuses `MapDiscPass` & `MapSheet`, calculated) |
| In-world Luau Script IDE (`ScriptPage`, `0x88`/`0x89`) + server-side AI helper (`api.nexus-projects.ai`) | Idle 0 ms on 30 Hz world tick (`ScriptAiWorker` runs off-tick; `poll_ai` checks empty mutex queue); `ScriptChecker` 7 AST+compile checks ran in 1 ms total (`VWScriptingTests`, Mac Debug); live `qwen4-35b-a3b` tool-call round trip 29.4 s off-tick (`ScriptDeskTest`) | SwiftUI sheet only while editor is open; 0 in-world GPU passes when closed (not timed on headset) | Bounded: <= 32 KiB/script workspace, <= 64 console lines, <= 16 pending AI jobs, <= 128 KiB AI HTTP response; 0 bytes/s network when idle | 0 extra Metal textures/buffers (SwiftUI sheet only) |
| Direct `.luau`/`.lua`/`.txt` script file import (`ScriptFileImport`, `ScriptPage` `.fileImporter`) | Idle 0 ms (user-triggered system file picker only; `ScriptFileImportTest` runs in < 5 ms on Mac) | 0 extra GPU passes (system file picker modal only; not timed on headset) | Bounded `FileHandle.read(upToCount: 32 KiB + 1)` transient read buffer (<= 33 KiB) | 0 bytes |
| Triangle-mesh SAH BVH physics & raycasting (`MeshBvh`, `ModelMeshBank`, Metal/HIP kernels) + Object Edit Mode (`ObjectEditPage`, `ObjectContentsView`) | 4,800-tri rotorcraft BVH build: 1.14–1.78 ms (Mac M5 Max Release), 1.99–2.13 ms (Ryzen AI MAX+ 395 `-O3`). 8,192 contact pairs / 32,768 rays: Mac 1T 5.25 / 6.86 ms (18T 0.74 / 0.88 ms); Linux 1T 4.85 / 7.68 ms (32T 0.95 / 0.81 ms). 65,536 pairs / 262,144 rays: Mac 1T 27.09 / 39.22 ms (18T 3.26 / 4.59 ms); Linux 1T 38.63 / 63.49 ms (32T 2.87 / 4.49 ms). Idle 0 ms; Edit Mode polls only while sheet is open. Measured, `vw_mesh_bench` (20 runs) | Tuned GPU compute kernels (0-byte scratch LDS/threadgroup BVH stack, `mismatch=0` vs CPU): **Mac M5 Max Metal** 8k/65k contacts 1.80 / 2.07 ms GPU (before 1.33 / 2.43 ms), 32k/262k rays 0.080 / 0.271 ms GPU (before 0.091 / 0.421 ms); **AMD `gfx1151` (Radeon 8060S)** 65k contacts 1.50 ms GPU (before 1.71 ms), 262k rays 0.645 ms GPU (before 1.76 ms); **AMD `gfx1201` (Radeon AI PRO R9700)** 65k contacts 2.21 ms GPU (before 2.55 ms), 262k rays 1.55 ms GPU. Vision Pro headset GPU not yet timed | 395 KiB per 4,800-tri model (`MeshNode` 32 B + `MeshTriangle` 64 B, shared once per SHA-256 across walking, raycast & dynamic physics, <= 16,384 physics tris/model <= 1.5 MiB); 0 extra network bytes (`CollisionShape` packed into bits 4–5 of `hold`) | 395 KiB resident BVH buffer per unique 4,800-tri mesh on GPU (uploaded once when geometry changes; 0 bytes/frame steady-state); 8 KiB on-chip LDS/threadgroup stack per workgroup |
| Workload-aware adaptive physics scheduler (`WorkloadPlanner`) + Native Metal Hardware RT & M5 Neural Accelerator AI-Core (`AiBroadphase`) experiments (`vw_rt_ai_bench`) | `WorkloadPlanner::adapt_plan` < 100 ns/step (0 allocations, EMA + hysteresis). Crossover measured on M5 Max: <= 1,024 rays CPU 1T wins (0.034–0.120 ms vs ~0.18 ms GPU round-trip); >= 2,048 rays GPU/RT wins | **Native Metal Hardware RT** (`MTLAccelerationStructure`, `mismatch=0`): 262,144 rays on 4,800 / 30,000 tris = **0.028 / 0.031 ms GPU** (wall 0.193 / 0.204 ms — **20× faster GPU** than Compute BVH `0.547 / 0.643 ms` and **854× faster** than CPU 1T; AS build 0.368 ms GPU for 30k tris). **M5 Neural Accelerator AI Cores (`matmul2d`, Metal 4.0)** vs scalar GPU ALU for `2048×2048×64` broadphase screening: **0.021 ms GPU (25.9 TFLOP/s)** vs 0.394 ms scalar GPU (**19.0× speedup**) | `WorkloadPlanner` 56 bytes/world | RT AS 495 KiB (4,800 tris) / 3,218 KiB (30,000 tris) only when RT offload is active; AI broadphase buffers allocated lazily |
| Clickable mesh vertex groups/parts (`0x8A`/`0x8B`), per-part open-door collision masks, and GPU keyframe part animations (`ThingAnimBook`, `Packed.metal`) | `ThingAnimBook::evaluate` on M5 Max (`-O2`, 20,000 runs): **0.000032 ms/frame** (`0.03 µs`) for 1 animated 7-part helicopter, **0.003087 ms/frame** (`3.09 µs`) for 100 animated 7-part helicopters; idle 0 ms | Reuses existing `PackedPass` draw calls (0 extra draw calls, 0 extra Metal buffer slots); static objects take a single uniform branch (`thing.material != 0`) with 0 pose reads; headset GPU time not measured | 0 extra bytes in `MeshTriangle` (64 B, `part_id` replaces `pad3`); 1 byte/vertex in `.vwmodel` `vertex_parts` when present; `VWThingClickPacket` / `VWThingAnimPacket` 0 bytes/s steady-state while playing (event-driven only) | 0 extra per-vertex VRAM (`part_id` packed in high 8 bits of `VWPackedPoint.material`); 48 B/part (`VWPartPose`) in transient `FrameMemory` only for animated instances (336 B for 1 7-part craft, 33.6 KiB for 100, 48 B idle) |

## A new feature

Add its row in the same pull request, with this in the text of it:

```
Cost of <feature>, for one / for many (how many):
CPU   before ... ms, after ... ms    (device, how often measured, spread)
GPU   before ... ms, after ... ms
RAM   before ... MB, after ... MB
VRAM  before ... MB, after ... MB
Network, for each person: ... bytes a second
```

- **CPU and GPU:** `vw_frame_times` draws the same views before and after; see
  [Keeping the app fast](Performance.md). On a device, Instruments (Metal System Trace) and the app's log.
  For the server, `Headless.ServerKeepsPace` and a server with many bots.
- **RAM and VRAM:** Instruments (Allocations, Metal resources), or Xcode's memory report. For the
  server, the largest memory of a run with bots (`/usr/bin/time -v`).
- Measure the idle case too: what does it cost everybody who does not use it? That should be nothing.
- Too dear? Make it cheaper with the same look. Do not take it out.

## Lemon Bot speech recognition

A Mac with an M3 Max running Lemonade 2026.50.10 transcribed the same synthetic question,
“Lemon Bot, where are we standing?”, through both models. After the first request,
Whisper-Base returned “Lemonbot, where are we standing?” in 70–80 ms across three requests.
Moonshine-Tiny-Streaming returned “Lemon vod, where are we standing?” in 315–384 ms across
two warm requests. Whisper-Base is the default. These are HTTP transcription times for one
clip during a build. End-of-speech to first audible reply has not been measured.

A follow-up used the same isolated PR #3930 server on Mac with a synthetic question,
the short name “Lemon Bot,” the answers “Yes” and “No,” and one second of digital silence.
Each model received the same 16 kHz mono clips four times. Whisper Large v3 Turbo and
Moonshine Medium Streaming were absent from the local catalog of downloaded models.

| Model | First HTTP reply | Warm median and range | Name in question / alone | Short answers missed | Nonempty replies to silence |
|---|---:|---:|---|---:|---:|
| Whisper Base | 8.59 s | 0.058 s (0.052–0.082) | Lemonbot / Lemon BOD | 0 of 8 | 4 of 4 |
| Moonshine Tiny Streaming | 4.73 s | 0.037 s (0.027–0.071) | 11-Bot / Lemon Bought | 0 of 8 | 0 of 4 |

The warm figures use the final 15 responses per model. Whisper's nonempty silence response
was the literal `[BLANK_AUDIO]`. The client discards that marker before chat. The forced
silent request tests the transcription service. It does not measure how often the live
microphone would send a silent clip. The numbers are limited to these synthetic inputs.

## Lemon Bot spoken reply prompt

In the [Mac text comparison](LemonBotModels.md), the longer prompt added 26 input tokens
in Bonsai and 24 in Gemma for the first name request. Later median reply times went from
0.33 to 0.43 seconds in Bonsai and 0.25 to 0.36 seconds in Gemma. The measured time includes
generating the entire reply. CPU and GPU times and RAM and VRAM deltas were unavailable
for this run. Mac in-game speech and Vision Pro playback were outside the text comparison.

## Lemon Bot Kokoro voice

On the Mac using a local Lemonade build of PR #3930, the same Willow Perch sentence
returned in 2.054 s for the first Heart request, then 0.596 s for Bella, 0.552 s for Emma,
and 0.571 s for Heart again. These are HTTP completion times. The 4.6 s Heart WAV
was accepted by AVAudioPlayer on Mac. Audio payload size is calculated as about 96 kB
per second of 24 kHz mono float PCM. Apple system voice and time to first audible sound
were not measured. CPU, GPU, RAM and VRAM deltas and headset playback remain unmeasured.
The production Mac player's start callback fired 264 ms after submitting that WAV and
24 ms on replay. The first playback was stopped after 300 ms and reported cancellation at
333 ms. The replay completed at 4.711 s. These callbacks measure software events.


## Lemon Bot shell and face

Calculated geometry rises from 84 to 1,728 triangles for one visible bot and from 1,680
to 34,560 triangles for twenty. Each name plate still adds two triangles. The renderer
uses the existing companion pass and generates the rounded shell from dimensions in the
shader, with no vertex asset or texture. The expression fits in existing padding in the
64-byte per-avatar GPU record. The renderer receives one local state value and continues
to use the frame's existing clock. No additional messages are sent to the world.

During transcription, reasoning and voice preparation, the existing visor fragment shader
draws scrolling terminal-style rows from the phase and frame clock. Geometry, draw calls,
textures and the per-avatar record size are unchanged. A Metal replay of the processing
branch rendered the three distinct phases at two times. That replay checks animation. The
change in GPU time, CPU time and memory use has not been measured.

In a paired Mac Debug trial, the same player spawned one bot on the same loopback world,
at the same camera position. The baseline used the original box shader. The updated
client used the rounded shader and private face states at `852e73af`. Both screenshots
show the stationary bot in daylight. Each first 20-second window includes spawning it.
Both windows reported 1,202 frames at 4.10 million pixels with no missed frames.

| Mac observation | Box | Rounded |
|---|---:|---:|
| Whole-frame GPU median / 95th percentile | 1.5 / 2.3 ms | 0.9 / 2.2 ms |
| App footprint / graphics allocation at window end | 727 / 189 MB | 738 / 185 MB |
| Process CPU median (range), 15 samples four seconds apart | 4.6% (4.0–7.6%) | 1.9% (1.0–7.6%) |
| Resident memory median over those samples | 209.3 MiB | 195.7 MiB |

These measurements include the whole app. Another rendering test was active during part
of the baseline run, and each version ran once. The values do not establish a speedup.
Graphics allocation uses shared memory on this Mac. Separate dedicated VRAM, headset
costs, many visible bots, and per-expression costs were not measured.

## Lemon Bot world questions

Calculated work for a turn that uses the scene includes one render-thread snapshot, one
target ray, and one scan of loaded building objects that keeps up to six nearby results.
Idle frames check one mailbox and allocate no snapshot. No additional GPU passes, textures
or buffers are used. A land question can add one existing authenticated world request.
Direct world replies use no chat completion. A model-assisted turn can request up to four
tools in one completion, then speak the verified facts locally. Each fact is limited to
1,200 characters. Snapshot waits time out after one second.
Active and idle CPU, GPU, RAM and VRAM deltas have not been measured.

On an M3 Max Mac, the production Swift client and turn handler at `041d3980` asked each
model eight matched world questions using synthetic scene facts and a guest inventory.
That earlier implementation used a second completion to phrase verified tool results.
Models ran on the local Lemonade machine. The first location question warmed the model.
Each row below covers one run, with speech capture and playback excluded.

| Model | First location answer | Median of seven subsequent world answers | Median added completion after a tool result (five requests) |
|---|---:|---:|---:|
| Bonsai 8B | 2.637 s | 0.791 s | 0.228 s |
| Gemma 4 E4B | 7.228 s | 1.466 s | 0.944 s |

Each model requested exactly the expected tool in seven of eight cases. Bonsai omitted the
pointed-object lookup. Gemma requested both location and surroundings for the question
about what was behind the player. In these cases the client used the relevant local fact.
Both identified the stone fountain and the bench behind the player, preserved uncertainty
about visibility and land ownership, and gave an unknown answer for the guest inventory
and game clock. Both answered a creative naming question. Gemma suggested going to a
place despite the bot being stationary. No movement was offered by the client.

### Eight spoken turns per model

At `050e6f52`, a physical Vision Pro transcribed locally. A Mac relayed chat to
Strix Halo and generated Heart speech with Kokoro. All 24 replies reached playback.
The development trace measured the following processing times, excluding
transcription, voice generation and playback. Each cell is one warm observation.

| Model | Location | Invent a town name |
|---|---:|---:|
| Qwen4 35B A3B Loom | 517 ms | 269 ms |
| Gemma 4 E4B GGUF | 914 ms | 346 ms |
| Qwen3.5 35B A3B GGUF | 1,957 ms | 1,237 ms |

The other six turns per round used client answers. Explaining an unknown object's
purpose took 26–27 ms of processing and 8,959–9,353 ms of playback. The shorter
response was checked in a text replay only. Cold-start savings and CPU, GPU, RAM
and VRAM deltas for model preparation have not been measured. A listening session
can add one catalog read, one health check and one load request on an empty server.

## Lemon Bot rover and LCD

On an Apple M3 Max, a 900 × 900 offscreen Metal draw compared the shell at
`239be09f` with the rover. Both used a fixed camera, simple lighting and one bot.
The draw cycled through idle, listening, waiting and speaking. After 40 warm-up
frames, the median of 200 frames gave these times. Memory is for the preview
process and its Metal allocations. On this Mac the two share physical memory.

| One bot | CPU encode and submit | GPU command buffer | Peak RAM | Metal allocation |
|---|---:|---:|---:|---:|
| Shell | 0.0083 ms | 0.0381 ms | 12,419,072 B | 8,388,608 B |
| Rover | 0.0080 ms | 0.0280 ms | 12,320,768 B | 8,388,608 B |

The calculated geometry rises from 1,728 to 3,456 triangles per bot.
The LCD uses the existing expression and audio level with no extra texture,
draw call or network message. This single comparison does not establish a
speedup or measure a full stereo frame on Vision Pro.

## Script interaction menus, multi-seat chairs, and physical hand controls

Measured in a standalone `-O2` arm64 microbenchmark (100,000 iterations) on this Mac for a
flying `Hold::Loose` helicopter with 3 menu options, 2 seats, and 2 hand-control parts:

| Metric | Before | After |
|---|---:|---:|
| `find_seated_pose` CPU (per frame while seated) | 0 ns | 57.8 ns |
| `PartHandControl::update` CPU (per frame during active joystick grab) | 0 ns | 103.2 ns |
| Client RAM (`PartHandControl` + per-object menu/seat/control state) | 0 B | 224 B + 72 B/option + 48 B/seat + 28 B/control (< 2 KiB/vehicle) |
| GPU passes / VRAM delta | 0 / 0 B | 0 / 0 B (reuses `OptionsDesk` and `ThingAnimBook` overrides) |

Network traffic is 0 B/s when idle, and capped at 30 Hz (~40 B per `VWThingClickPacket`,
calculated from FlatBuffers payload) only while a player is actively deflecting a grabbed
control. Physical Vision Pro hand-tracking runtime and live multi-player server CPU were
not measured on hardware in this run.

## VWLoomRender 2-level pure-Loom 3D engine (Apple M5, AMD Strix Halo, AMD RDNA 4)

Measured with `vw_loom_world_bench` running one identical kernel
(`projects/VWLoomRender/kernels/Trace/LoomWorldTrace.loom`) compiled via `loom-compile`
to `LoomWorldTrace.apple10.metallib` (18 KB), `LoomWorldTrace.gfx1151.hsaco` (29 KB),
and `LoomWorldTrace.gfx1201.hsaco` (29 KB). Scene: 10 instances (2× 5,711-triangle
`vision_helicopter.glb` + tower/pad/radar/crates), 11 TLAS nodes, 3,803–3,805 BLAS nodes,
5,919 triangles, 64×64 terrain heightfield, analytical Fresnel ocean, and full 2-level BVH
sun shadows (1 warmup + 15 timed frames):

| GPU / Backend | 1280×720 avg (best) | 1920×1080 avg (best) | 1080p FPS | 1080p Throughput |
|---|---:|---:|---:|---:|
| Apple M5 Max (`apple10`, `MetalChip`) | 1.022 ms (0.585 ms) | 1.246 ms (1.239 ms) | 802.5 FPS | 3,328.0 Mrays/s |
| AMD Strix Halo Radeon 8060S (`gfx1151`, `AmdChip` HSA, zero Vulkan) | 1.307 ms (1.159 ms) | 2.930 ms (2.871 ms) | 341.2 FPS | 1,415.2 Mrays/s |
| AMD Radeon AI PRO R9700 (`gfx1201`, `AmdChip` HSA, zero Vulkan) | 1.965 ms (1.921 ms) | 3.438 ms (3.340 ms) | 290.8 FPS | 1,206.2 Mrays/s |

Cross-GPU 1920×1080 pixel parity across all 6,220,800 RGB channels: `apple10` vs `gfx1151`
max channel diff `1/255` (mean `3.05e-6`, `0.0%` differing by `> 2`); `gfx1151` vs
`gfx1201` max diff `0` (bit-for-bit identical). Calculated GPU buffer footprint for the
scene is ~613 KB for BVH/triangles/colors/terrain plus 8.29 MB for the 1080p RGBA8 output
framebuffer (< 9 MB total, zero extra RAM/VRAM when the default `Metal` backend is active).

### Paired live Mac A/B: Metal vs. Pure-Loom (SAH TLAS + analytic primitives + 4-scale turf + clouds)

Measured in `VisionWorldMac` Debug (`1280×800` = `1.02M` pixels, 120 Hz display, M5 Max) on
the live production Town Square (2,738 placed objects, 5,901 BLAS triangles, `-EnterOnLaunch YES`)
and open land, using `LoomWorldTrace.apple10.metallib` (32 KB), `LoomWorldTrace.gfx1151.hsaco`
(53 KB), and `LoomWorldTrace.gfx1201.hsaco` (57 KB):

| Metric (M5 Max, 1280×800 @ 120 Hz) | Metal (`ScenePasses`) | Pure-Loom (`VWLoomRender`, before opt) | Pure-Loom (`VWLoomRender`, optimized) |
|---|---:|---:|---:|
| Open land GPU time (median / 95%) | 0.50 ms / 0.70 ms | — | **0.34 ms / 0.34 ms** |
| Live 2,738-object town GPU (median / 95%) | **0.60 ms / 0.80 ms** | 5.90 ms / 6.34 ms | **1.92 ms / 1.99 ms** *(locked 120 Hz, 3.1× speedup)* |
| Process CPU % (steady-state median) | 29.6% | 74.1% | **26.7%** *(TLAS cached)* |
| Graphics memory allocation | 219 MB | 181 MB | **186 MB** *(−33 MB)* |
| App memory footprint (at 20 s) | 681 MB (711 MB peak) | 638 MB (684 MB peak) | **634 MB** *(653 MB peak)* |

With `8×8` tiled wave coherence, back-face/distance shadow skip, 1-instance tight SAH TLAS
leaves, analytic primitives, 4-scale turf, and clouds (`vw_loom_world_bench`, 10 instances,
6,047 tris, 15 runs):
- **Apple M5 Max (`apple10`):** **1.097 ms** (best **0.468 ms**, 911.8 FPS) at 720p; **1.013 ms** (**986.7 FPS**, **4.09 Brays/s**) at 1080p.
- **AMD Strix Halo `gfx1151` (HSA, zero Vulkan):** **0.961 ms** (**1,041.0 FPS**) at 720p; **2.193 ms** (**455.9 FPS**, best 2.090 ms, **+44%** vs un-tiled) at 1080p.
- **AMD RDNA 4 `gfx1201` (HSA, zero Vulkan):** **1.626 ms** (614.8 FPS) at 720p; **2.954 ms** (338.5 FPS) at 1080p.

### Terrain-first clamping + Camera-ordered Front-to-Back TLAS + Frustum Pruning

Adding (1) terrain-first & sea-first `t_limit` clamping (`+0.015 m` flush-plaza epsilon) + exact
root-AABB `tmax` exit clamping on primary & shadow rays, (2) zero-workgroup-memory camera-ordered
front-to-back stackless TLAS (`LoomBvhBuilder::build_tlas(..., focus)`), deferred BLAS metadata
loads on analytic primitives, and (3) lazy 12-sector frustum cone + 24 m 360° shadow-bubble +
distance/size pruning in `LoomSceneSync` (2,738 placed objects -> 1,612 active TLAS instances):

- **Workgroup-stack ablation (M5 Max):** A 6 KB `buffer.alloca<workgroup>` per-lane BVH stack
  reduced Apple M5 threadgroup occupancy and regressed live Town Square from **1.92 ms** to
  **2.10 ms** (open land 0.34 ms -> 0.37 ms); replacing it with camera-ordered front-to-back
  stackless traversal (`0 B` workgroup memory) restored full occupancy and beat the baseline.
- **Live Town Square (`VisionWorldMac` Debug, 1280×800 @ 120.0 Hz, M5 Max, 1,612 active / 2,738 total):**
  - Open land GPU: **0.34 ms** median / **0.34 ms** 95% (vs Metal 0.50 ms / 0.70 ms).
  - Live Town Square GPU: **1.74–1.79 ms** median / **1.84–1.85 ms** 95% *(3.3× faster than initial 5.90 ms)*.
  - Process CPU: **21.6%** steady-state (26.8% during `-SaveFrames 14` PNG capture; vs Metal 29.6%).
  - Memory: **645 MB** footprint (678 MB peak), **185 MB** graphics (vs Metal 681 MB / 219 MB).
- **Standalone 1080p `vw_loom_world_bench` (10 instances, 6,047 tris, 64×64 rolling island, 15 runs; cross-GPU parity `apple10` vs `gfx1151` max diff `2/255`, `0.0000% > 2`; `gfx1151` vs `gfx1201` max diff `0`):**
  - **Apple M5 Max (`apple10`):** **0.976 ms** (best **0.550 ms**, 1,024.1 FPS) at 720p; **1.019 ms** (best 1.014 ms, **981.5 FPS**, **4.07 Brays/s**) at 1080p.
  - **AMD Strix Halo `gfx1151` (Linux HSA, zero Vulkan):** **1.036 ms** (best **0.909 ms**, 964.8 FPS) at 720p; **2.346 ms** (best 2.244 ms, **426.3 FPS**) at 1080p.
  - **AMD RDNA 4 `gfx1201` (Linux HSA, zero Vulkan):** **1.625 ms** (best 1.582 ms, 615.4 FPS) at 720p; **2.967 ms** (best 2.893 ms, **337.1 FPS**) at 1080p.

### Tile Binning + Smart Aligned-Box Fast-Path + Shadow-Caster TLAS + Zero-Copy Blit + Compact Quantized BVH

Added (1) GPU screen-space `32×32` tile binning (`LoomTileClear.loom` + `LoomTileBin.loom`, triple-buffered `MemoryUse::OnlyChip` tile tables with explicit `MTLFence` encoder barriers on untracked `MTLResidencySet` buffers), (2) smart axis-aligned box fast-path (`kFlagAlignedBox`, activated only when a box rotation is an exact signed permutation matrix `<= 1.0005` L1 norm so rotated boxes and curved/mesh geometry stay exact), (3) full-res sun-ordered Shadow-Caster-Only TLAS skipping flat ground slabs (`LoomQuantizedBvh::build_shadow_tlas`; an optional half-res shadow mode was prototyped and removed after visual inspection showed 2×2 blocky shadow artifacts on doorways/stalls), (4) zero-copy GPU-to-GPU blit (`LoomBlit.metal` reads `MetalChip`'s triple-buffered `MTLBuffer` directly synchronized via `MTLSharedEvent` compute-done + blit-done events, removing the 4 MB/frame CPU `replaceRegion` copy and staging `MTLTexture`), and (5) optional 16-byte conservatively quantized BVH (`LoomWorldTraceQ`, Graphics menu `Compact Quantized BVH`, default OFF).

- **Live Town Square (`VisionWorldMac` Debug, 1280×800 @ 120 Hz, M5 Max, zero-copy GPU blit + `MTLFence`):**
  - **Default Full-Res (`LoomWorldTrace`, 32 B FP32 BVH):** Open land **0.35 ms** median / **0.35 ms** 95%; live Town Square **1.39–1.97 ms** median across camera angles (`1,106–1,461` active inst, `2,181–2,901` shadow nodes), process CPU **14–28%** (down from 21.6–29.6% before zero-copy), RSS **258–265 MB** (dedicated VRAM / `footprint` not re-sampled to avoid macOS DevTools auth prompt).
  - **Compact Quantized BVH (`LoomWorldTraceQ`, 16 B/node, optional toggle):** Open land **0.35 ms** median; live Town Square **2.51–2.59 ms** median (`1,493` active inst, `2,965` shadow nodes), process CPU **9.6–20.6%**, RSS **261–266 MB**, cutting TLAS buffer size by **50%** (`16 B/node` vs `32 B/node`) at the cost of extra per-node unpack + aligned-box AABB fetch ALU on M5.
- **Standalone `vw_loom_world_bench` (10 instances, 6,047 tris, 64×64 rolling island, 15 runs; cross-GPU 1080p parity across all 6,220,800 RGB channels: `apple10` vs `gfx1151` max diff `2/255`, `0.000000% > 2`; `apple10` vs `gfx1201` max diff `2/255`, `0.000000% > 2`; `gfx1151` vs `gfx1201` max diff `0`):**
  - **Apple M5 Max (`apple10`):** **0.980 ms** (best **0.507 ms**, **1,020.3 FPS**) at 720p; **1.063 ms** (best 1.061 ms, **940.4 FPS**, **3.90 Brays/s**) at 1080p.
  - **AMD Strix Halo `gfx1151` (Linux HSA, zero Vulkan):** **0.985 ms** (best **0.936 ms**, **1,014.8 FPS**) at 720p; **2.288 ms** (best **2.168 ms**, **437.1 FPS**) at 1080p *(+2.5% faster than 2.346 ms)*.
  - **AMD RDNA 4 `gfx1201` (Linux HSA, zero Vulkan):** **1.705 ms** (best 1.671 ms, 586.5 FPS) at 720p; **3.045 ms** (best 2.985 ms, **328.4 FPS**) at 1080p.

### Pure-Loom 5-Pass Coherence Architecture + Exact Metal Visual Parity (M5 Max, AMD `gfx1151`, AMD `gfx1201`)

Replaced screen-space tile binning (`LoomTileClear`/`LoomTileBin`) with a 5-pass pure-Loom compute pipeline (`LoomShadowDepth` cached `2048×2048` packed-u16 sun shadow map, `LoomPreZ`/`LoomPreZHilly` `2×4`-corner visibility pre-pass, `LoomFindEdges` 2-object vs complex edge splitter, concurrent `Order::Beside` loop-free `LoomWorldTrace` + zero-BVH `LoomEdge2Prim` + exact `LoomEdgeResolve`/`LoomEdgeResolveQ`, and cached `1024×1024` 2-layer `LoomBakeClouds`), plus added a matching `2048×2048` 3D directional shadow map (`ShadowMapPass`) to the Metal backend for apples-to-apples comparison. Brought Pure-Loom to full visual parity with Metal: exact `Atmosphere.h` sky/daylight/haze (no ACES), `Thing.metal` `kLooks[]`/`painted()` Fresnel reflections & specular glint, 2-layer self-shadowed cirrus+cumulus clouds + cloud shadows, startup-decoded `1024×1024×6` mipmapped `ground-detail.ktx` RGBA8 terrain atlas + `GroundMix.h`/`Ground.h` biomes (128×128×4 m grid), and `.vwmodel` PBR material colors + UV texture sampling (`TriUv`) in `LoomEdgeResolve`/`LoomEdgeResolveQ`.

- **Quantitative visual parity (`VisionWorldMac` Debug, `1280×800`, live Town Square, Metal + 3D shadows vs Pure-Loom Full):**
  - Mean brightness: Metal `153.44` vs Pure-Loom `153.07` (`-0.37 / 255`, `0.14%`).
  - Mean Absolute Error (all RGB channels, live moving clouds included): **`2.39 / 255` (`0.94%`)**, PSNR **`29.61 dB`**.
- **Live Town Square (`VisionWorldMac` Debug, `1280×800`, 1,612 active / 2,738 total instances, `2048×2048` 4-tap PCF 3D shadows, M5 Max):**
  - **Pre-visual-parity v22b (`120 Hz` unlocked):** Pure-Loom Full **`0.56 ms`** median / **`0.56–0.57 ms`** 95% compute (+ `0.1 ms` blit ≈ `0.66 ms` total GPU) vs Metal + 3D shadows `0.60–0.70 ms` median / `0.80 ms` 95% total GPU.
  - **Full visual parity (30 KB loop-free `LoomWorldTrace`, paired locked-screen run at 4 Hz):**
    - **Metal (`ScenePasses` + `ShadowMapPass`):** **`0.7 ms`** median / `2.1 ms` 95% GPU; **718 MB** RAM (766 MB peak), **239 MB** graphics.
    - **Pure-Loom Full (`LoomWorldTrace`):** **`0.77 ms`** median compute (+ `0.1 ms` blit; steady-state 120 Hz `0.80 ms` median / `0.81 ms` 95% / `0.93 ms` worst measured before loop-free compaction); **700 MB** RAM (756 MB peak), **253 MB** graphics (`+14 MB` vs Metal including the 32 MB decoded `ground-detail` atlas + 4 MB cloud map + 8 MB packed-u16 shadow map).
    - **Pure-Loom Compact (`LoomEdgeResolveQ`, 16 B quantized BVH):** **`0.78 ms`** median compute; **702 MB** RAM (758 MB peak), **251 MB** graphics.
- **Standalone 1080p `vw_loom_world_bench` (identical `.loom` source across all 3 GPUs, 10 instances, 6,047 tris, 64×64 hilly island, 15 runs; **3-GPU cross-vendor pixel parity: `apple10` vs `gfx1151` vs `gfx1201` `MAE = 0.0000`, `max_diff = 0` across all 6,220,800 RGB channels — 100.000% bit-exact**):**
  - **Apple M5 Max (`apple10`, `MetalChip`):** **0.720 ms** avg (best **0.641 ms**, **1,388.7 FPS**, **5,759.1 Mrays/s**) at 1080p (`1.597 ms` / best `0.866 ms` at 720p cold start).
  - **AMD Strix Halo Radeon 8060S (`gfx1151`, Linux HSA, zero Vulkan):** **0.674 ms** (best **0.592 ms**, **1,483.9 FPS**) at 720p; **1.064 ms** (best **1.015 ms**, **939.5 FPS**, **3,896.4 Mrays/s**) at 1080p *(**2.15× faster** than prior 2.288 ms)*.
  - **AMD Radeon AI PRO R9700 (`gfx1201`, Linux HSA, zero Vulkan):** **1.693 ms** (best **1.601 ms**, **590.7 FPS**) at 720p; **2.730 ms** (best **2.568 ms**, **366.3 FPS**, **1,519.3 Mrays/s**) at 1080p *(+11.5% faster than prior 3.045 ms)*.

Stereo Vision Pro M5 hardware frame times, iOS runtime, unlocked-display 120 Hz Metal-vs-Loom timing of the final 30 KB loop-free parity kernel, live `.vwmodel` ASTC page texture decoding from `PictureLibrary` into `model_atlas`, native HW RT intrinsics in `loom-compile`, avatars in Loom, and Windows Strix Halo were not measured/tested in this run.

### Switchable Hardware RT Support (`kRenderFlagHardwareRt`, Apple M5 Max + AMD RDNA 3.5 / RDNA 4)

Added pure low-level Loom hardware raytracing kernels (`low.func.def ... asm { ... }` + `low.invoke`, zero compiler-side BVH lowering, pinned to `Geramy/hrx-system:loom-exp` `f127fba9`) for both Apple Silicon (`metal.air.core` `rt_intersect_ray` over `MTLAccelerationStructure` TLAS/BLAS in `LoomMetalRtEntries.loom`) and AMD RDNA 3.5 / RDNA 4 (`amdgpu.rdna3_5.core` / `amdgpu.rdna4.core` `image_bvh_intersect_ray_nsa` over greedy-SAH 4-wide 64 B `AmdBox16Node` + 64 B `AmdTriNode` BVH4 in `LoomAmdBvh4.hpp` and `LoomAmdRtEntries.loom`), selectable via **Settings > Graphics > Hardware RT Support** (`LoomWorldRenderer` / `LoomRtSupport`). Key kernel & driver optimizations: `MemoryUse::OnlyChip` GDDR6 VRAM framebuffer placement (`AmdDriver` ReBAR), HSA Barrier-AND packet for true concurrent `Order::Beside` dispatch on AMD, 20-slot bank-conflict-free LDS stack (`5,120 B`, `private_segment_fixed_size = 0`), bit-31 `cell_has_terr` terrain-raymarch culling on interior object cells, `8192`-WG dispatch, lazy camera register loading across RT traversal, analytic primitive BLAS fast-path, and grid-matched `PreZ` terrain march.

Measured with `vw_loom_world_bench` (`1920×1080`, 15 runs; **Island** = 10 instances, 6,047 tris, 64×64 hilly island; **Heavy Town** = 152 instances, 303 TLAS nodes, 12 helicopters + 100 triangle-mesh buildings + 32 spheres + 8 props; **Apple Native Metal RT** = 1-pass `metal::raytracing::intersector<triangle_data, instancing>` reference shader with simple shading and no clouds/ground atlas/UVs/ACES):

| GPU / Backend (1920×1080) | Island SW-BVH | Island HW-RT (avg / best) | Island FPS (Throughput) | Heavy Town SW-BVH | Heavy Town HW-RT | Heavy Town FPS (Speedup) |
|---|---:|---:|---:|---:|---:|---:|
| **Apple M5 Max (`apple10`, Loom)** | 0.505 ms *(0.493 prof)* | **0.287 ms** *(0.274 prof / 0.280 best)* | **3,486 FPS** *(14.46 Grays/s)* | 1.333 ms | **0.330 ms** *(shadow 0.216)* | **3,029 FPS** *(4.04× vs SW)* |
| *Apple Native Metal RT (ref, no clouds/tex/ACES)* | — | *0.281–0.372 ms* *(+rt_shadow 0.283–0.372)* | *2,690–3,559 FPS* | — | *0.289 ms (no sh) / 0.313 ms (+sh)* | *3,198–3,460 FPS* |
| **AMD RDNA 4 `gfx1201` (Radeon AI PRO R9700, HSA)** | 0.588 ms *(1.036 pre-opt)* | **0.282 ms** *(0.279 best; 2.115 pre-opt)* | **3,552 FPS** *(14.73 Grays/s; **7.5×** opt)* | 1.511 ms | **0.465 ms** *(0.441 split; 1.080 pre-opt)* | **2,152 FPS** *(3.25× vs SW)* |
| **AMD Strix Halo `gfx1151` (Radeon 8060S, HSA)** | 0.838 ms | **0.475 ms** *(0.464 best; 0.853 pre-opt)* | **2,106 FPS** *(8.73 Grays/s; 1.76× vs SW)* | 2.167 ms | **0.747 ms** *(1.744 pre-opt)* | **1,339 FPS** *(2.90× vs SW)* |

- **720p (`1280×720`) Island HW-RT:** Apple M5 Max **0.160 ms** (best **0.159 ms**, **6,253 FPS**); AMD `gfx1201` **0.177 ms** (best **0.161–0.172 ms**, **5,653 FPS**); AMD `gfx1151` **0.247 ms** (best **0.242 ms**, **4,050 FPS**).
- **3-GPU Visual Parity (`1920×1080`, all 6,220,800 RGB channels):** `gfx1151` HW-RT vs `gfx1201` HW-RT `MAE = 0.0000/255`, `max_diff = 0` (**100% bit-exact**); Apple M5 Max HW-RT vs AMD `gfx1201` HW-RT `MAE = 0.0004/255`, `>2px = 0.001%`, **PSNR `65.72 dB`**; Apple M5 Max SW-BVH vs HW-RT `MAE = 0.0345/255`, **PSNR `45.89 dB`**.
- **CPU / RAM / VRAM cost:**
  - **CPU:** 0 ms/frame steady-state overhead when `tlas_dirty == false` (hardware TLAS/BLAS rebuilt only when scene geometry/instances change; `LoomRtSupport` uses zero-overhead compile-time CRTP `if constexpr`). Idle cost when `Hardware RT Support` is OFF: 0 extra dispatches, 0 extra TLAS/BLAS allocations.
  - **RAM / VRAM (calculated from scene buffers):** ~0.5–1.5 MB for hardware BLAS/TLAS on Island (6,047 tris; Metal `MTLAccelerationStructure` or AMD 64 B `AmdBox16Node` + `AmdTriNode` BVH4 — 50% smaller than 128 B `Box32`); 0 B extra framebuffer or intermediate hit-buffer VRAM (fused `EdgeResolveRt` / `EdgeResolveAmdRt` uses 5,120 B on-chip LDS per AMD workgroup and 0 B on Metal).
  - **Network:** 0 bytes/s.
- **Not tested in this run:** Physical Apple Vision Pro M2 fallback / M5 headset stereo runtime, iOS/iPadOS devices, live production Town Square server benchmark (remote server at `10.89.61.100` returned `"server is full"` / `"world is closed"`), and Windows AMD Strix Halo runtime.

### Loom Default on All Platforms + Full-Parity Native Metal Engine RT + Ubuntu/Windows Installers (`v0.1.0`)

Promoted **Loom (with Hardware RT ON by default)** to the primary default renderer on all platforms (`GraphicsSettings::use_loom_renderer()` on macOS/iOS/visionOS with automatic fallback to `Metal RT` → `Metal`; `VWDesktop` `vision_world` on Ubuntu Linux & Windows with `AmdChip<LoomGfx1201>` → `AmdChip<LoomGfx1151>` → `MetalChip` → `LoomSoftwareRenderer`), bundled all 42 prebuilt Loom render kernels (`14` `.apple10.metallib` + `14` `.gfx1151.hsaco` + `14` `.gfx1201.hsaco`, `1.1 MB` total) into Apple app bundles and CPack desktop installers, and wired full-parity **Native Metal Engine Hardware RT** (`MetalRtPresenter` + `MetalRtWorld.metal` — cached `1024×1024` 2-layer periodic clouds, cloud shadows, terrain + `ground-detail` biome atlas, Atmosphere sky/haze, Fresnel ocean, smooth primitives, UV textures, live HW-RT shadows) into `WorldPasses` and `Settings > Graphics`.

- **Apples-to-apples Full-Parity 1080p Benchmark on Apple M5 Max (`vw_loom_world_bench`, `1920×1080`, 15 runs, merged `main`):**
  - **Island (`10` instances, `6,047` tris):** **Loom HW-RT (`apple10`)** = **`0.274 ms`** steady-state profiled (**`3,650 FPS`**; 15-run wall avg `0.357 ms`, best `0.342 ms`) vs **Full-Parity Native Metal RT** = **`0.497 ms`** (**`2,013 FPS`** with live HW-RT shadows; `0.682 ms` warm-up primary) — Loom HW-RT is **`1.81×` faster** than Native Metal RT at matching visual parity.
  - **Heavy Town (`152` instances, `303` TLAS nodes, 12 helicopters, 100 buildings, 32 spheres):** **Loom HW-RT (`apple10`)** = **`0.330 ms`** (**`3,026 FPS`**, `4.0×` vs Loom SW-BVH `1.315 ms`) vs **Full-Parity Native Metal RT** = **`0.560 ms`** (**`1,785 FPS`** with live HW-RT shadows; `0.526 ms` without) — Loom HW-RT is **`1.70×` faster**.
- **Desktop Client (`vision_world`) & CPack Installers (`v0.1.0`):**
  - **Ubuntu `x86_64` CI-built package live on AMD RDNA 4 (`gfx1201`, `10.10.13.8`, `1920×1080`, 15 frames incl. cold start + CPU readback):** auto-selected **`Loom Hardware RT (AMD gfx1201)`**, **`0.543 ms/frame` (`1,843.0 FPS`)**.
  - **macOS Apple M5 Max (`1280×720`, 5 frames incl. cold start + readback):** auto-selected **`Loom Hardware RT (Apple Silicon)`**, **`1.199 ms/frame` (`834 FPS`)**.
  - **Installer package sizes (GitHub Actions `ubuntu-24.04` & `windows-latest` CI verified):** `visionworld_0.1.0_amd64.deb` (`5.1 MB`, verified via `apt-get install`), `VisionWorld-0.1.0-Ubuntu-x86_64.tar.gz` (`5.2 MB`), `VisionWorld-0.1.0-Windows-x64.exe` (`661 KB`, NSIS `/S` silent install verified), `VisionWorld-0.1.0-Windows-x64.zip` (`560 KB`).
  - **Idle / RAM / VRAM / Network:** `MetalRtPresenter` allocates GPU buffers and `MTLAccelerationStructure` lazily only when `Metal RT` is active (`0 B` VRAM / `0 ms` CPU when using Loom or classic Metal); `MetalRtWorld` adds `4 MB` cached `1024×1024` RGBA8 cloud map + `0.5–1.5 MB` BLAS/TLAS when active (reuses `LoomSceneSync`, `LoomScenePool`, `GroundTextures`, and `loom_blit`). Prebuilt bundled kernels add `~0.25 MB` per Apple app bundle (`14` `.apple10.metallib`) and `~0.85 MB` per Linux/Windows desktop package (`28` `.hsaco`). Network: `0 bytes/s`.
- **Not tested in this run:** Interactive window runtime of `VisionWorldMac.app` (compiled/signed cleanly with all 14 `.apple10.metallib` + `default.metallib` kernels), physical Apple Vision Pro M2/M5 and iOS/iPadOS hardware runtime (visionOS & iOS CI archives passed on PR #88), and physical Windows AMD Strix Halo GPU hardware (Windows CI ran MSVC x64 build, tests, NSIS silent install, and CPU software-fallback smoke render on `windows-latest`).

### Smooth Mesh Shading, Analytic Chamfered Box Bevels, & C1 Smooth Terrain Normals

Added (1) crease-angle (`56.6°`) area-weighted smooth vertex normals (`LoomSmoothNormals`, 32-bit unsigned octahedral packing in `TriUv` `32 B -> 48 B`) with Phong barycentric interpolation in `LoomWorldTrace.loom` (`LoomEdgeResolve*`) and `MetalRtWorld.metal` / `MetalNativeRtBench.mm` (also fixed a pre-existing `48 B` vs `64 B` `MeshTriangle` stride bug in `@sample_model_uv`), (2) zero-geometry analytic rounded-box SDF bevel normals (`bevel = 0.04` unit / `<= 3.5 cm` world) on `@hit_unit_box` and `@hit_aligned_box`, and (3) C1 bilinearly-interpolated corner central-difference terrain normals in `@sample_terrain_grad`.

- **Apple M5 Max (`1920×1080`, `vw_loom_world_bench`, before vs after):**
  - **Island Loom HW-RT (`10` inst, `6,047` tris):** `0.274 ms` → **`0.279 ms`** (`+0.005 ms`, **`3,584 FPS`**, best `0.278 ms`).
  - **Heavy Town Loom HW-RT (`152` inst):** `0.330 ms` → **`0.343 ms`** (`+0.013 ms`, **`2,918 FPS`**).
  - **Full-Parity Native Metal RT:** Island `0.497 ms` → **`0.447 ms`**; Heavy Town `0.560 ms` → **`0.547 ms`**.
- **RAM / VRAM / Disk:** `TriUv` grew `+16 B/tri` (`32 B → 48 B`, `+94 KiB` for `6,047` Island tris; `0` extra GPU buffer bindings); prebuilt 42 kernels `1.1 MB → 1.2 MB`. Network: `0 bytes/s`.
- **Not tested in this run:** Live AMD `gfx1151`/`gfx1201` hardware benchmark of the recompiled `.hsaco` kernels (all 28 AMD `.hsaco` kernels compiled cleanly via `compile_render_kernels.py`), interactive `VisionWorldMac.app` window launch, and physical Vision Pro/iOS hardware.

### Vision Pro Foveated Loom Rendering, Anti-Shimmer Ground Filtering, & Unlimited Server Cap

Fixed Vision Pro Loom rendering (`DepthUse::TestAndWrite` in `LoomPresenter.mm`/`MetalRtPresenter.mm`, asymmetric stereo frustum offset, live `MTLRasterizationRateMap` eye-tracked foveated tracing + linear-space inverse-LUT `LoomBlit.metal`, bilinear `@sample_cloud_sun`, true trilinear `@sample_ground_trilinear` with 2-patch `lv1`, PreZ on open hilly terrain, direct `prebuilt/` bundling in `LoomRenderBundle.cmake`), eliminated grass micro-shimmer by computing per-row local foveated pixel spacing `0.5 * |ndcy[y0] - ndcy[y1]|` and isotropic grazing footprint `1.25 * max(cos_g, 0.22)` in `LoomWorldTrace.loom`, fixed `DeviceDirectory::find()` to fall back to the live local WireGuard mesh peer list when `fetch_mesh_peers` fails, removed the hardcoded `256`-player cap (`--max-players 0` = unlimited up to OS/VM socket limits, `max_guests = 128`), and raised Linux `RLIMIT_NOFILE` to `rlim_max` in `OpenFileLimit.cpp`.

- **16-Frame Human Micro-Tremor (`0.03°` pitch/yaw) Grass Shimmer & Distance-Sharpness Test on Apple M5 Max (`1728×1520` Vision Pro foveated LUT, `test_grass_shimmer`):**
  - **Steady GPU time:** `2.22 ms` → **`1.74 ms`** (flat horizon `pitch=8°`) / **`1.90 ms`** (close feet `pitch=50°`) — faster due to higher-mip cache locality at far grazing angles.
  - **Inverted-LOD fix (`cos_g >= 0.005`, distance-graded softness `0.90x → 1.65x`, `fine >= -1`, far `0.57m` dirt noise fade):** close grass sharpness (RMS gradient) jumped **`11.04` → `18.89`** (`+71%` crisper individual blades at `1.7–4 m`, `mip 0.09` at feet vs `0.86` before), while far-horizon undersampling dropped from **`10.8×–22.5×` → `0.6×`** (`far` flicker RMS **`1.56`** at `pitch=8°`, pitch-black calm horizon).
- **Vision Pro Simulator (`check_drawing.py`, `3840×2160` stereo):** `0` Metal validation errors, `0` invalid-depth pixels.
- **CPU / RAM / VRAM / Network:** `cam_mem_` adds `4 * (w + h)` bytes per eye (`+13 KiB` at `1728×1520`, calculated); `blit_lut` adds `258 * 2 * 4 = 2,064 B` per frame; server `--max-players 0` adds `0 B` idle overhead and `0 bytes/s` network overhead.
- **Not tested in this run:** Physical Vision Pro M5 in-headset live GPU telemetry (app compiled, verified bit-for-bit against all 14 `.apple10.metallib` kernels, and installed onto physical Vision Pro), and live AMD `gfx1151`/`gfx1201` benchmark of the recompiled `.hsaco` kernels.

### Direct Full-Screen Loom HW-RT (`LoomTraceFullRt`) + Adaptive 4× RGSS Edge Anti-Aliasing (`LoomEdgeAaRt`) + Zero Sector Culling

Removed the 130° quantized sector cull and short small-object distance cuts in `LoomSceneSync.hpp` (now keeps the full 360° city within `300 m`, eliminating building/lantern pop-in and TLAS rebuilds on head turns; also set `keep_origin = true` for imported meshes). Replaced the `2×4` coarse `LoomPreZRt` / `LoomFindEdges` / `LoomEdge2Prim` split on Apple Silicon Hardware RT with direct 1-pass exact `LoomTraceFullRt` (eliminating `3,168–11,877` corrupted/clipped/culled pixels per 720p frame where thin poles disappeared or back surfaces poked through eaves/windows/curbs) followed by `LoomEdgeAaRt` (4× Rotated-Grid Sub-Pixel Hardware RT on every object silhouette, building corner, window edge, pole, curb, and shadow boundary, early-exiting in 4 L1 loads on interior pixels).

- **36-Frame Real City Walk (`TownPlan`, `2,734` objects, `1280×720`, Apple M5 Max `apple10` HW-RT, `test_city_video`):**
  - **Before (`LoomPreZRt` + `LoomEdge2Prim` + 130° sector cull, no AA):** `0.50 ms` avg GPU, `600–1,932` objects culled per frame, `3,168–11,877` corrupted pixels (`0.34%–1.29%`) vs exact RT.
  - **Exact 1-spp RT (no PreZ, no cull, no AA):** `1.15 ms` avg GPU (`2,734/2,734` objects).
  - **After (`LoomTraceFullRt` + `LoomEdgeAaRt` 4× RGSS, full 360° `2,734/2,734` objects):** **`1.20 ms`** avg GPU (`0.77–1.07 ms` steady-state, only **`+0.05 ms`** over 1-spp exact RT for full 4× RGSS geometric anti-aliasing; `0` culled/clipped pixels).
- **RAM / VRAM / Disk:** Reuses `pre_inst_mem_` for per-pixel `hit_id` (`w * h * 4 B`, e.g. `10.5 MB` at `1728×1520`); adds 2 `.apple10.metallib` kernels (`16` Apple / `44` total prebuilt kernels). Network: `0 bytes/s`.
- **Vision Pro Simulator (`check_drawing.py`):** `0` Metal validation errors in 12 s of drawing, every pixel has a valid depth.
- **Not tested in this run:** Live in-headset stereo GPU timing on physical Vision Pro M5 (`VisionWorld.app` built and verified bit-for-bit against all 16 `.apple10.metallib` kernels; headset was asleep/`unavailable` at install time), and live AMD `gfx1151`/`gfx1201` hardware benchmark (AMD still uses `LoomPreZAmdRt` / `LoomEdgeResolveAmdRt`).

### Automatic Nexus Session Renewal & 401 Recovery (`NexusSession`, `DeviceDirectory`)

Added proactive 12-hour Ed25519 session renewal (`NexusSession::renew_session_if_due()`, half of Nexus's 24-hour JWT lifetime, with 60 s failure backoff) inside `NexusSession::join()` for all long-running daemons (`vw_server_nexus`, `vw_keeper`, `vw_machine`) plus reactive HTTP `401` re-authentication and `refresh_mesh_peers()` in `DeviceDirectory::find()` so expired or invalidated tokens never lock out returning/new players without restarting the tunnel.

- **Cost:** `0 B` GPU / VRAM, `+16 B` RAM per `NexusSession` (two `steady_clock::time_point` timestamps, calculated), `0 ms` per-frame/per-tick CPU (`steady_clock` check once per 5 s `Housekeeping` tick), `~1 KB` HTTPS auth round-trip once every `12 h` (`< 0.0001 bytes/s` average network).
- **Verified:** `WorldGroupTest.ANewPlayerConnectsAfterTheServersSessionExpires` (failed with `"closed the connection"` before fix, passed after), `NexusSessionTest.RenewsItsSessionBeforeExpiry`, and `15/15` tests in `WorldGroupTest`/`NexusSessionTest`/`DeviceDirectoryTest`.
