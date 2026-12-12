# Vision World

A shared virtual world for Apple Vision Pro, with an authoritative C++ server.

## Build

Needs CMake 3.28, Ninja, Python 3 and a C++20 compiler.

```sh
cmake --preset debug
cmake --build --preset debug
ctest --preset debug
```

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
