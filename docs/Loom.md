# Compute kernels in Loom

Kernels for the M5 can be written in Loom, whose compiler writes Metal libraries. This is off
by default, and no kernel of the app uses it yet.

```sh
cmake --preset xcode -DVW_LOOM=ON
```

- The first build gets the compiler at the commit in `cmake/libraries/loom.cmake` and builds
  it, about a minute on an M5 Max. It is kept in `~/Library/Caches/VisionWorld/loom` for all
  build folders.
- To put a kernel into the app, call `vw_add_loom_kernels(VisionWorld src/Work/Move.loom)`.

## Every kernel needs a Metal version too

Kernels are compiled for the M5 alone, and matrix kernels, which use its neural accelerators,
run only there. The M2 takes the version in Metal's language, and so does any headset whose
system refuses the library.

Libraries from this compiler have run on an M5 Mac and in the simulator, never on a real headset.
