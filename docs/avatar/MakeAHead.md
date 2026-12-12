# Make a head

A head is the mesh `Head` with its `Eyes`, `Teeth`, `Tongue`, `Brows` and `Lashes`. It fits every body, because all of them share one ring of points at the neck.

## Steps

1. Open `tools/avatar/template/template.blend`, save it under a new name and delete `Body`.
2. Select `Head`. In Object Data Properties > Shape Keys, choose `Basis`. Everything you change there changes all face shapes with it.
3. Change the form in Sculpt Mode. Moving points is fine. Adding or deleting points breaks the face shapes.
4. **Do not move the ring at the neck**, in any shape key.
5. Move `Eyes`, `Teeth`, `Tongue`, `Brows` and `Lashes` so that they fit. Then put the bones `leftEye` and `rightEye` into the middle of the eyeballs, and `jaw` in front of the ears, where the jaw turns.
6. Look at each shape key with the value 1, above all `eyeBlinkLeft`, `eyeBlinkRight`, `jawOpen` and `mouthClose`. Lids and lips must close without a gap. See [FaceShapes.md](FaceShapes.md).
7. Set all shape keys back to 0. Export and check as in [MakeABody.md](MakeABody.md).

The face at rest is seen most. Give it a relaxed, slightly friendly look.

## The neck ring

The ring has 42 points. Their places, normals and weights are in `skeleton.json` under `neckSeam`. All three must be the same in head and body: a place that differs is a hole, a normal that differs is a line in the light, and a weight that differs is a hole as soon as the head turns.

A head from somewhere else has another neck. Cut it above its own neck, and join it to the lowest part of the template's head.

## A head from a scan

This does not exist yet. `skeleton.json` names 24 landmarks on the standard head, such as the corners of the eyes, so that a scan can be fitted to it later.
