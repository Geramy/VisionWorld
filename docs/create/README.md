# Make things for Vision World

This guide is for everybody who wants to make something: a chair, a skin, a body, clothes, or a door
that opens by itself. You need no knowledge of our code.

Vision World is drawn 90 times a second, for each eye, on a headset. So the guide says two things
about everything: how to make it, and how to make it **light**, so that a place full of things still
feels calm.

## What do you want to make?

The times are rough guesses for somebody who knows their 3D or painting program.

| You want to make | You need | It takes | Does it work today? |
|---|---|---|---|
| Something from our [five shapes](Objects.md#our-own-shapes) | Only the app | Minutes | **Works today** |
| [An object](Objects.md): a chair, a lamp, a car | Blender or another 3D program that saves `.glb` | An hour to a few days | **Works from the version of 13 December 2026**, up to [50,000 triangles](Objects.md#limits-of-one-file) |
| [A skin](Skins.md): face, hands and body, tattoos, make-up | Any painting program | An evening | **Coming** |
| [Clothes, hats, glasses](Wearing.md) | Blender | A day or more | **Coming.** You can choose among ours today |
| [A whole avatar](Avatars.md) | Blender, and Python for the check | Some days | **Coming.** The template and the check are there today |
| [A script](Scripts.md): a door, a lift, a small game | A text editor | Minutes to hours | **Server runtime & Luau API** |
| [A flyable helicopter](Helicopter.md): `.glb` craft + hand-control joints | Blender + Luau scripts | An hour to a day | **Works with physical joints & rotorcraft scripts** |

"Coming" means that we have decided how it will work and that you can prepare. What you make by
these pages will fit.

## Read this one

[**Making it fast**](Fast.md) has the few rules that decide whether your thing is light or heavy,
with our own measurements. If you read only one page, read that one.

## Good to know

- Everything is in **metres**, with y up. A chair is 0.9 m high in the file, as it is in your room.
- A file for an object is one `.glb`, with its pictures inside.
- **One file has [limits](Objects.md#limits-of-one-file).** How many things you may bring, in a day
  or in all, has none.
- What you may bring, and what others can do about it, is in the [rules of the world](Rules.md).

## If something does not work

The app says in plain words what is wrong with a file. For bodies, [Checking](../avatar/Checking.md)
explains each message. Still stuck? See [Help and contact](../Support.md).
