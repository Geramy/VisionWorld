# Vision World

A shared virtual world for Apple Vision Pro, with an authoritative C++ server.

## Build

Needs CMake 3.28, Ninja, Python 3 and a C++20 compiler.

```sh
cmake --preset debug
cmake --build --preset debug
ctest --preset debug
```

## Run a server with bots

```sh
build/debug/projects/VWServer/vw_server
build/debug/projects/VWBot/vw_bot --count 20 --seconds 0
```

Bots are players without a headset. They use the same client code as the app.
`--behaviour` picks `stand`, `wander`, `circle`, `teleport` (a cheater that the
server must refuse) or `mixed`. `vw_bot` fails when a bot cannot join, misses
updates, is moved back without cheating, or cheats and gets away with it. The
test suite runs the same check as `Headless.ServerAndBots`.

This connection is for development: it has no encryption or sign-in. The server
listens only to its own machine unless you pass `--listen`.

## Run on Apple Vision Pro

Needs Xcode and `flatc` 25.12.19 on the `PATH`.

```sh
cmake --preset xcode -DVW_APPLE_TEAM=<your team id>
open build/xcode/VisionWorld.xcodeproj
```

Choose the `VisionWorld` scheme and your headset, then press Run. The project is
generated: change `projects/VWClient/VisionWorldApp.cmake`, not the project in
Xcode, and run the first command again after adding a file.

See [docs/CodeStyle.md](docs/CodeStyle.md) before adding code.
