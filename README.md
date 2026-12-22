# Nexus Vision World

> **Download & Play:**
> - **Apple (iPhone, iPad, macOS & Apple Vision Pro):** [Join the Public TestFlight](https://testflight.apple.com/join/3akAbeB5) (`https://testflight.apple.com/join/3akAbeB5`)
> - **Ubuntu Linux & Windows:** [Latest GitHub Release (v0.2.0)](https://github.com/Geramy/VisionWorld/releases/latest)

[![A ship flies over the sea at sunset, past floating islands and a city of lights](docs/pictures/film.webp)](https://github.com/Geramy/VisionWorld/releases/download/media/vision_world_intro.mp4)

*Our film of where we want to go, not of how it looks today. Click it to download it with sound (27 MB).*

**A shared virtual world powered by our Loom hardware ray-tracing engine on Apple Metal and AMD GPUs.**
Explore a full-scale planet of mountains, beaches, sea, clouds and towns across macOS, Ubuntu Linux,
Windows, iOS/iPadOS, and Apple Vision Pro.

The client and server are written in C++20, with rendering and physics accelerated by Loom GPU
compute and hardware ray-tracing kernels (`apple10` on Apple Silicon Metal, `gfx1151` & `gfx1201` on
AMD RDNA 3.5 / RDNA 4 over ROCm/HSA, zero Vulkan), alongside full-parity native Metal RT and classic
Metal fallbacks.

## Built for Apple Metal & AMD

- **Loom Hardware RT Engine (default on all platforms):** One pure GPU compute and hardware ray-tracing pipeline across Apple Silicon (`MetalChip` + `MTLAccelerationStructure`) and AMD RDNA 3.5 / RDNA 4 (`AmdChip` over HSA AQL queues, zero Vulkan). See [Rendering with Loom on AMD & Apple Metal](docs/LoomRendering.md).
- **Full-parity Native Metal RT & classic Metal:** Switchable live in `Settings > Graphics` (`Loom`, `Metal RT`, `Metal`) with automatic fallback on older GPUs or multi-threaded CPU.
- **Native desktop, mobile & XR clients:** Ready-to-install packages for Ubuntu Linux (`.deb` / `.tar.gz`) and Windows (NSIS `.exe` / `.zip`) on [GitHub Releases](https://github.com/Geramy/VisionWorld/releases/latest), plus macOS, iOS/iPadOS, and Apple Vision Pro via [Apple TestFlight](https://testflight.apple.com/join/3akAbeB5).
- **Apple Vision Pro support:** Full-scale stereo XR with eye-and-hand pinching, tracked arms and hands, and 90 Hz foveated rendering on M2 and M5 headsets.

### 1080p Loom Hardware RT Performance (Full Visual Parity)

| GPU / Backend (`1920×1080`) | Island (`10` inst, `6,047` tris) | Heavy Town (`152` inst) |
|---|---:|---:|
| **Apple M5 Max (`apple10`, Loom HW-RT)** | **0.274 ms** (`3,650 FPS`) | **0.330 ms** (`3,026 FPS`) |
| **AMD RDNA 4 `gfx1201` (Loom HW-RT, HSA)** | **0.282 ms** (`3,552 FPS`) | **0.465 ms** (`2,152 FPS`) |
| **AMD Strix Halo `gfx1151` (Loom HW-RT, HSA)** | **0.475 ms** (`2,106 FPS`) | **0.747 ms** (`1,339 FPS`) |
| *Apple M5 Max — Full-Parity Native Metal RT* | *0.497 ms (`2,013 FPS`)* | *0.560 ms (`1,785 FPS`)* |

Full numbers, cross-GPU parity (`PSNR 65.72 dB` Apple vs AMD; bit-exact across AMD GPUs), and memory/CPU costs are tracked in [docs/Costs.md](docs/Costs.md).

![On a beach below a mountain range: four people stand beside the menu, with round buttons to the left and a round map to the right](docs/pictures/headset.jpg)

*All pictures of the world on this page come directly from the app.*

![Your own arm in a yellow pullover points ahead. Around you, people point and wave on a green hill](docs/pictures/hands.jpg)

*Your avatar's arm, where your own is. Others see you point, and you see them.*

## Goals

- **Feel like you are really there.** One connected planet with real mountains, sea, snow, sky and
  weather, as sharp as each GPU and headset can draw it.
- **One unified GPU engine.** Write compute and hardware ray-tracing kernels once in Loom and run
  them natively on Apple Metal and AMD GPUs without vendor lock-in.
- **Be yourself.** Your own likeness and your own body in the world, not a cartoon.
- **Meet as if in one room.** Talk, sit down together and hold meetings in offices and rooms that
  people build.
- **Own and script a place.** Claim land, build on it, animate and script objects with Luau, and
  join cities into states and countries.
- **Make, buy and sell.** Clothes, objects and vehicles imported from standard `.glb` 3D formats.
- **Connect safely, without an account.** People and worlds meet inside the encrypted
  [Lemonade Nexus](docs/Nexus.md) network.
- **Grow.** More servers for more world.

## Works today

- **Loom Hardware RT & Metal RT rendering:** 5-pass GPU coherence ray tracer with 2-layer periodic clouds, cloud shadows, Fresnel ocean, 11 km terrain with biomes, UV-textured meshes, and 3D shadows
- **Every platform:** macOS, Ubuntu Linux, Windows, iPhone, iPad, and Apple Vision Pro
- **Mesh-accurate physics:** Triangle-mesh SAH BVH collision and raycasting on CPU, GPU, and hardware RT/AI cores with adaptive workload scheduling, loose physical objects, and helicopter aerodynamics
- **Object Edit Mode & Luau Scripting IDE:** Inspect geometry, toggle physics/collisions, manage object contents, write or import `.luau` scripts with an AI helper, and target clickable/animated mesh vertex groups (doors, seats, controls)
- **Live Town Square & planet:** A full round planet with mountains, beaches, sea, weather, and a populated town
- **Controls for every device:** Keyboard/mouse, touch, game controller, and Vision Pro eye-and-hand pinching
- **Avatars & custom skins:** Choose body, hair, and clothes, or paint your own skin texture and wear it live
- **Voice & Lemon Bot:** Spatial/group voice chat plus an in-world voice assistant bot
- **Building & `.glb` import:** Place primitives or import 3D models with collision meshes and part animations
- **Maps, land & inventory:** Corner minimap, expandable world map, city/land claiming and subdivision, nested inventory folders, friends, and chat

| ![A snowy ridge high above green land, with more mountains in the haze](docs/pictures/mountains.jpg) | ![A woman in a purple shirt stands beside a window with people, skin and hair to choose from](docs/pictures/look.jpg) |
|---|---|
| High up in the snow, with land as far as 11 km | Choosing your look, with your figure beside you |
| ![A woman on a beach. Beside her are the rows Go to, Ask to be friends and Block](docs/pictures/options.jpg) | ![A large round map of coasts and mountains hangs in the world, with the rows Jump here, Claim this land and Mark this place](docs/pictures/map.jpg) |
| Context options on people, objects, and land | The large map: jump to a place, claim it or mark it |

## Coming next

- Full interactive UI and Nexus live-world networking inside the Ubuntu Linux & Windows `VWDesktop` client (plus native Windows AMD GPU Loom dispatch)
- Avatar skinning and rendering inside the Loom ray-tracing pipeline
- Outfits, layered clothes, tattoos, make-up, and custom avatar face/body shapes
- Fine-grained land permissions and seated meeting rooms
- Scanning real-world objects and people directly into the world
- Multi-region cities, floating islands, and ships

## How it is made

| Project | What it does |
|---|---|
| `VWLoomRender` | Pure Loom GPU compute and hardware ray-tracing renderer for Apple Metal (`apple10`) and AMD (`gfx1151`, `gfx1201`) |
| `VWDesktop` | Native Ubuntu Linux and Windows desktop client (`vision_world`) with CMake CPack installers |
| `VWClient` | Apple client renderer (`Loom`, `Metal RT`, `Metal`), SwiftUI menus, Object Edit Mode, and Vision Pro support |
| `VWScreen`, `VWMac`, `VWPhone` | Native apps for macOS, iOS, and iPadOS sharing the same engine |
| `VWClientCore` | Shared client logic: walking, maps, land, chat, object inspection |
| `VWPhysics` | Rigid-body solver, triangle-mesh SAH BVH collision, Loom GPU/RT/AI backends, and rotorcraft physics |
| `VWScripting` | Server-side Luau scripting runtime, script checker, and off-tick AI script assistant |
| `VWServer` | Authoritative world server: movement validation, loose physics, scripts, and claims |
| `VWLand`, `VWInventory`, `VWLoose`, `VWFiles` | Land ownership, nested inventories, loose objects, and imported asset storage |
| `VWNature` | Planetary terrain, biomes, ocean, atmosphere, and cloud weather |
| `VWStorage` | PostgreSQL persistence and schema migrations for land, inventories, messages, and scripts |
| `VWShared` | Cross-platform FlatBuffers packets, TCP/UDP sockets (POSIX & Winsock2), and shared world types |
| `VWNexusNet` | Lemonade Nexus encrypted peer/server transport, keeper, desk, and world server entrypoints |
| `VWVoice`, `VWBot` | Opus voice transport and automated test/showcase bots |
| `VWFrameTimes` | Automated GPU frame-time benchmarking on macOS |
| `VWScanCore`, `VWScanMaker` | Photogrammetry pipeline turning photos into real-scale `.glb` models |

## Help build this

Much is still open, from small first tasks to whole parts of the engine and world.

- [Open tasks](https://github.com/Geramy/VisionWorld/issues): what is wanted, what exists already, and how to verify it
- [Good first tasks](https://github.com/Geramy/VisionWorld/issues?q=is%3Aissue+is%3Aopen+label%3A%22good+first+issue%22)
- [The rule book](CONTRIBUTING.md): how we build and test, and [the rules for coding agents](AGENTS.md)
- Branches that begin with `wip/` hold work that somebody can carry on

## Documentation

**Start here**
- [Rendering with Loom on AMD & Apple Metal](docs/LoomRendering.md)
- [Knowledge Base (Creator Tutorials & Luau API)](docs/kb/README.md)
- [Build and test](docs/Build.md)
- [Run it on Mac, iPhone and iPad](docs/Screens.md)
- [Run it on Apple Vision Pro](docs/VisionPro.md)
- [How to play](docs/Playing.md)
- [Lemon Bot](docs/LemonBot.md)
- [Make things for the world](docs/create/README.md) ([how to make a flyable helicopter](docs/create/Helicopter.md))
- [Help and contact](docs/Support.md)
- [Privacy](docs/Privacy.md)

**Running a world**
- [The server](docs/Server.md)
- [Playing through the Nexus network](docs/Nexus.md)
- [The database](docs/Database.md)

**Working on the code**
- [Code style](docs/CodeStyle.md)
- [Round buttons](docs/Buttons.md)
- [Launch arguments and checks](docs/LaunchArguments.md)
- [Drawing the world](docs/Drawing.md)
- [Keeping the app fast](docs/Performance.md)
- [What every shader costs](docs/Shaders.md)
- [What each feature costs](docs/Costs.md)
- [Send the app to TestFlight](docs/TestFlight.md)
- [What others wrote, with their licences](docs/Notices.md)
- [Packets](docs/Packets.md)
- [The planet](docs/Planet.md)
- [Owning land](docs/Land.md)
- [Physics](docs/Physics.md)
- [Things on land](docs/Things.md)
- [Things from files](docs/Imports.md)
- [Scanning things](docs/Scanning.md)
- [Compute kernels in Loom](docs/Loom.md)
- [The body of an avatar](docs/avatar/Skeleton.md)
- [Scripts in the world](docs/scripting/ScriptGuide.md)

## Licence

The code is under the [MIT License](LICENSE). What others wrote keeps its own licence, see
[their list](docs/Notices.md).
