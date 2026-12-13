# Physics

`VWPhysics` moves everything that has weight: balls that are thrown, boxes that are stacked,
whatever falls, rolls or is pushed. It is our own library, made for a world that is a real ball.

- **Places** are whole steps of 1/65,536 m from the centre of the planet. What touches is
  worked out in small numbers around the things themselves, so it is equally exact everywhere.
- **The same bytes** on the server and on every device, on arm64 and on x86_64. So a device can
  show the next steps ahead, and the server seldom has to correct it.
- **What lies still sleeps** and costs nothing. A world that was stored can be put in asleep
  (`Thing::is_at_rest`), so a town of 60,000 things that nobody touches needs no first look.

## What a game registers

The library knows nothing of the server or the apps. A game brings parts along, each with a
number of its own, and they have their turn in the order of the numbers:

| Part | Says |
|---|---|
| `IGravity` | What pulls at a place |
| `IGround` | The heights of a piece of land |
| `IForce` | What wind, water or wings do to things |
| `ITouchFilter` | Who may touch whom |
| `IListener` | Hears what touched, hit, fell asleep or woke up |

Materials, shapes and kinds of things are numbers in a `Catalogue`, so scripts can use them.
`tests/World/RegisteringTest.cpp` is a small complete example.

Shapes are balls, boxes, capsules and **hulls**: the tightest cover around up to a few dozen
points, for stones, roofs and whatever else is not round or square. `HullMaker` works out the
sides, the weight and how it turns.

## How often

The world makes 30 steps a second, one for each tick of the server (`Settings::kStepsPerSecond`).
Inside a step, what touches is worked out in several smaller parts (`parts_per_step`), so that
stacks stand. Whoever draws more often shows something between two known steps. A person's own
walking does not wait for steps and keeps the pace of their device.

Nothing fast goes through a wall: what will meet within the step touches already, and
`WorldState::stop_at_walls` keeps the middle of whatever tumbles on its own side.

## Stages

A step is a row of stages: forces, boxes, neighbours, contacts of pairs, contacts with the
ground, solver, movement. Each has flat arrays as input and output and is cut into units that
do not need each other. So it can run on several threads or on another back end, whole or in
part, and the plan may change between two steps. The plain C++ version of each stage is always
there and is what every other one is compared with.

### On a graphics chip

The solver can also run on the M5 (`apple10`) and on the two AMD chips `gfx1151` and `gfx1201`,
with the same bytes as result. Its kernels are in `projects/VWPhysics/kernels`, written in C++ for
the Loom compiler. This is off until a program adds the back end to its `Crew` and lets it help in
the `StagePlan`. Without such a chip, or when it is late, the processor does the work.

```sh
tools/physics/kernels.py compile <loom-compile> kernels gfx1151 gfx1201
VW_KERNELS=kernels build/release/projects/VWPhysics/VWPhysicsTests --gtest_filter='ChipSolver*'
VW_KERNELS=kernels VW_CHIP=gfx1201 VW_THREADS=8 build/release/tools/physics/vw_physics_bench fall20000
```

On a Mac with an M5 the chip is `apple10`, and the compiler is the one that the build keeps in
`~/Library/Caches/VisionWorld/loom`. For AMD it has to be a Loom compiler for those chips. After a
change in a `.cxx`, run `kernels.py translate <folder of loom-import-cxx>`: it writes the `.loom`
texts anew.

## Try it

On a Mac, a window to stack, throw and drag things in:

```sh
cmake --build --preset debug --target vw_physics_playground
build/debug/tools/physics/vw_physics_playground
```

With `--film FOLDER 8` it opens no window and writes the pictures of 8 seconds into a folder.

## Water and wheels

- **`IWater`** tells where the surface is and how the water streams. `Floating` lifts what is under
  it, part by part, so that planks turn flat, and holds back what moves through it. It looks for
  the speed at the end of the step at which all forces fit. Light things would bounce otherwise,
  as they swing faster than the world steps.
- **`ICars`** knows which things are cars, what their drivers want, and the road below a place.
  `Driving` is everything else: springs, tyres, engine, brakes and air. Wheels are no things of
  their own, so a car costs little more than a box.

## Things that people hold and throw

`VWLoose` is the game's use of the library for balls, boxes and whatever else people pick up.

- **Holding** draws a thing to where the hand wants it, never harder than an arm can. So a wall
  holds it back, and what cannot follow slips out of the hand.
- **Throwing** is letting go: the thing keeps the speed it had in the hand.
- **The server decides.** `LooseDesk` hears the hands, moves everything on, and tells each
  person about the things within 60 m: near ones 10 times a second, far ones 3 times. What lies
  still was told exactly once and costs nothing.

What that costs a server, for example with 20 people and 200 things that are kept moving:

```sh
cmake --build build/release --target vw_loose_cost
build/release/tools/physics/vw_loose_cost 20 200
```

## Things that people build

What people build never moves, and nobody walks through it. `PlacedShapes` says what each
shape is in the physics: boxes and balls as they are, round ones with twelve sides. On a device
`SolidThings` follows what the server tells about the things around the player, a part in each
frame, so that a new city does not hold up the picture. People walk against walls, up ramps and
kerbs, and stand on top. What the player is just moving lets them through.

The server asks `ThingFooting` when somebody says that they stand above the land: on top of a
thing they may, in the empty air they may not. `ThingWalls` refuses whoever went right through a
thing, also when they changed their app. It looks for a way around first, as moves get lost, and
who leans into a wall may only come out where they went in. What somebody may move themselves, or
was not told about, does not stop them.

## What it costs near a player

```sh
cmake --build build/release --target vw_physics_near
build/release/tools/physics/vw_physics_near --real-time
```

The same runs in the app with [`-MeasurePhysics YES`](LaunchArguments.md#physics).

## Make it faster

```sh
cmake -S . -B build/release -G Ninja -DCMAKE_BUILD_TYPE=Release
cmake --build build/release --target VWPhysicsTests vw_physics_bench
tools/physics/physics_bench.py build/release
```

- It runs the tests first, as no time counts when one of them fails.
- With two build folders, `before,after`, the scenes take turns, and it says how much faster
  the second one is and how large the noise.
- `--keep` adds the numbers to `tools/physics/results.csv`.
- `-DVW_PHYSICS_YARDSTICKS=ON` also builds the same scenes with Jolt and Box3D, and
  `--yardsticks` plays them too. Nothing that ships links those two.
