# Scanning things

`vw_make_scan` makes a model from photos of one thing. It runs only on a Mac with Apple
silicon, because it uses Apple's Object Capture.

```sh
cmake --preset release
cmake --build --preset release --target vw_make_scan
build/release/projects/VWScanMaker/vw_make_scan PHOTOS chair.glb
```

`PHOTOS` is a folder with nothing but photos of the thing. The result is one `.glb` file in
metres, standing upright on the origin, with the meshes `Thing`, `Thing_LOD1` and
`Thing_LOD2` for near, middle and far.

| Option | What it does |
|---|---|
| `--height METRES` | Sets the size, when the photos do not tell it |
| `--surroundings` | Keeps the floor and whatever else is around the thing |
| `--keep FOLDER` | Leaves the single pictures and the `.usdz` files in a new folder |

## Where the real size comes from

Photos alone do not know how large a thing is. The tool takes the first of these it finds:

1. **A list of camera places**, `cameras.json` beside the photos: where each picture was
   taken, in metres. The scan page of the phone app will write it.
2. **Spatial photos**, as Apple Vision Pro takes them. They hold two pictures and the distance
   between the two lenses, which also tells which way is up.
3. `--height`.

The last line of the output says which one was used.

## Taking good photos

- Put the thing where you can walk all the way round it, in even light.
- Take about 30 photos: one round at the height of the thing, one from above, one in between.
  Neighbours should show mostly the same.
- Let it fill much of the picture, and stand still for each photo.
- Shiny, clear, very thin and plain white things do not work well. Nothing may move.

The underside and whatever else no photo shows is guessed.

## Checking a model from elsewhere

`vw_check_model MODEL.glb` says whether Vision World can take a `.glb` file, also one from
Blender or another tool. It runs on Linux too. A model is one file with its pictures inside:

- at most 32 MB, 100,000 triangles in all levels together, pictures of 4096 pixels a side,
- at most 100 m long, in metres with y up,
- as many materials as it likes; coarser levels are meshes with names ending in `_LOD1`,
  `_LOD2` and `_LOD3`.

A model with a skeleton is read as it stands, without its movements. Pictures in other files are
counted as missing. Packed files (Draco, Meshopt, KTX2) are refused, and the tool says so.

## What has been tried

A drawn chair of 0.50 × 0.50 × 0.90 m, seen in 21 stereo photos, came out as
0.51 × 0.51 × 0.915 m. Photos of real things have not been tried yet.
