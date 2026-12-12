# Vision World

A shared virtual world for Apple Vision Pro, with an authoritative C++ server.

## Build

Needs CMake 3.28, Ninja, Python 3 and a C++20 compiler.

```sh
cmake --preset debug
cmake --build --preset debug
ctest --preset debug
```

For Apple Vision Pro, use the `visionos` or `visionos-simulator` preset. These
also need Xcode and `flatc` 25.12.19 on the `PATH`.

See [docs/CodeStyle.md](docs/CodeStyle.md) before adding code.
