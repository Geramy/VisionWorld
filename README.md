# Nexus Vision World

[![A ship flies over the sea at sunset, past floating islands and a city of lights](docs/pictures/film.webp)](https://github.com/Geramy/VisionWorld/releases/download/media/vision_world_intro.mp4)

*Our film of where we want to go, not of how it looks today. Click it to download it with sound (27 MB).*

**A shared virtual world powered by our Loom hardware ray-tracing engine on Apple Metal and AMD GPUs.**
Explore a full-scale planet of mountains, beaches, sea, clouds and towns across macOS, Ubuntu Linux,
Windows, iOS/iPadOS, and Apple Vision Pro.

The client and server are written in C++20, with rendering driven by Loom compute and hardware
ray-tracing kernels (`apple10` on Apple Silicon Metal, `gfx1151` / `gfx1201` on AMD RDNA 3.5 &
RDNA 4 over HSA), plus full-parity native Metal RT and classic Metal fallbacks.

## Built for Apple Metal & AMD

- **Loom Hardware RT Engine (default):** One pure GPU compute and hardware ray-tracing pipeline across Apple Silicon (`MetalChip` + `MTLAccelerationStructure`) and AMD RDNA 3.5 / RDNA 4 (`AmdChip` over ROCm/HSA, zero Vulkan). See [Rendering with Loom on AMD & Apple Metal](docs/LoomRendering.md).
- **Native desktop & mobile apps:** Runs natively on macOS, Ubuntu Linux (`.deb` / `.tar.gz`), Windows (NSIS `.exe` / `.zip`), iPhone, and iPad.
- **Full-parity Metal RT & classic Metal:** Switchable in Settings (`Loom`, `Metal RT`, `Metal`) with automatic fallback on older GPUs or CPU.
- **Apple Vision Pro support:** Full-scale stereo VR/XR with eye-and-hand pinching, tracked arms and hands, and 90 Hz foveated rendering on both M2 and M5 headsets.

![On a beach below a mountain range: four people stand beside the menu, with round buttons to the left and a round map to the right](docs/pictures/headset.jpg)

*All pictures of the world on this page come directly from the app.*

![Your own arm in a yellow pullover points ahead. Around you, people point and wave on a green hill](docs/pictures/hands.jpg)

*Your avatar's arm, where your own is. Others see you point, and you see them.*

## Goals

- **Feel like you are really there.** One connected planet with real mountains, sea, snow, sky and
  weather, as sharp as each headset can draw it.
- **Be yourself.** Your own likeness and your own body in the world, not a cartoon.
- **Meet as if in one room.** Talk, sit down together and hold meetings in offices and rooms that
  people build.
- **Own a place.** Claim land, build on it, join cities into states and states into countries.
- **Make, buy and sell.** Clothes, objects and land, brought in from the formats that 3D artists
  already use.
- **Connect safely, without an account.** People and worlds meet inside the encrypted
  [Lemonade Nexus](docs/Nexus.md) network.
- **Grow.** More servers for more world.

## Works today

- **A world to walk in:** mountains, beaches, sea, clouds and weather, with land in sight as far as 11 km
- **On every platform:** macOS, Ubuntu Linux, Windows, iPhone, iPad, and Apple Vision Pro
- **Moving without a controller:** look at a place and hold a pinch with the left hand to walk there, choose things with the right hand, hop to jump; a game controller works too
- **Your look:** choose who you are, your skin, hair and clothes, with a life-size figure beside you
- **Your own skin:** paint it on a picture with any program, wear it, and everybody near sees it
- **Your voice:** talk with the people around you
- **Building:** put things on your land by hand, or bring in 3D models of your own as `.glb` files
- **Your phone with the headset:** pair them and type on the phone
- **Maps:** a round map in the corner, a large one to pull and spread, and travel to a place or a person
- **People:** bodies that walk, run, look around and blink, in clothes that bend with them
- **Body language:** people near you see you wave, point, nod and move your fingers, as you really do
- **Being together:** friends, and chat with everyone around you, with one friend or in a group. What people say nearby hangs above their heads
- **Land of your own:** claim a city, name it, cut it into pieces, join them, or make a road for everyone
- **An inventory like a disk:** folders in folders with your notes and places, to keep or give to friends
- **Options on everything:** pinch and hold on the ground, a person or the map to see what you can do

| ![A snowy ridge high above green land, with more mountains in the haze](docs/pictures/mountains.jpg) | ![A woman in a purple shirt stands beside a window with people, skin and hair to choose from](docs/pictures/look.jpg) |
|---|---|
| High up in the snow, with land as far as 11 km | Choosing your look, with your figure beside you |
| ![A woman on a beach. Beside her are the rows Go to, Ask to be friends and Block](docs/pictures/options.jpg) | ![A large round map of coasts and mountains hangs in the world, with the rows Jump here, Claim this land and Mark this place](docs/pictures/map.jpg) |
| Pinch and hold on somebody to see what you can do | The large map: jump to a place, claim it or mark it |

## Coming next

- **Speed:** three times as fast with the same look, for both headsets. [What is done and what is open](https://github.com/Geramy/VisionWorld/issues/34)
- The first town: houses to walk into around a square with a clock tower
- Clothes to put on and take off anywhere, outfits, tattoos and make-up, and clothes of your own
- Your own face and shape for your avatar
- Meetings with seats and rooms
- Saying who may do what on your land
- Scanning things and people into the world
- Scripts that bring things to life, with a helper that writes them
- Cities, floating islands and ships

## How it is made

| Project | What it does |
|---|---|
| `VWLoomRender` | Pure Loom GPU compute and hardware ray-tracing renderer for Apple Metal (`apple10`) and AMD (`gfx1151`, `gfx1201`) |
| `VWDesktop` | Native Ubuntu Linux and Windows desktop client (`vision_world`) with CPack installers |
| `VWClient` | The Apple client renderer (`Loom`, `Metal RT`, `Metal`), menus, and Vision Pro hand/eye support |
| `VWScreen`, `VWMac`, `VWPhone` | The apps for Mac, iPhone and iPad, sharing the same engine |
| `VWClientCore` | What every client shares and no headset is needed for: walking, maps, land, chat |
| `VWServer` | The world itself. It checks every step and every claim |
| `VWLand` | The rules of owning land |
| `VWInventory` | The rules of what people have: folders, rights and the trash |
| `VWStorage` | Keeps land, people, friends and inventories in PostgreSQL |
| `VWShared` | Packets, sockets and terrain for both sides |
| `VWNexusNet` | Brings players and server together inside the Lemonade Nexus network |
| `VWBot` | Players without a headset, for tests and for company |
| `VWFrameTimes` | Measures how long the Mac takes to draw the headset's view |
| `VWScanCore`, `VWScanMaker` | Turn photos of a real thing into a model in its real size |

## Help build this

Much is still open, from small things for a first try to whole parts of the world.

- [Open tasks](https://github.com/Geramy/VisionWorld/issues): what is wanted, what exists already and how to tell that it is done
- [Good first tasks](https://github.com/Geramy/VisionWorld/issues?q=is%3Aissue+is%3Aopen+label%3A%22good+first+issue%22)
- [The rule book](CONTRIBUTING.md): how we build and test, and [the rules for coding agents](AGENTS.md)
- Branches that begin with `wip/` hold work that somebody can carry on

## Documentation

**Start here**
- [Knowledge Base (Creator Tutorials & Luau API)](docs/kb/README.md)
- [Build and test](docs/Build.md)
- [Run it on Apple Vision Pro](docs/VisionPro.md)
- [Run it on Mac, iPhone and iPad](docs/Screens.md)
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
- [Rendering with Loom on AMD & Apple Metal](docs/LoomRendering.md)
- [The body of an avatar](docs/avatar/Skeleton.md)
- [Scripts in the world](docs/scripting/ScriptGuide.md)

## Licence

The code is under the [MIT License](LICENSE). What others wrote keeps its own licence, see
[their list](docs/Notices.md).
