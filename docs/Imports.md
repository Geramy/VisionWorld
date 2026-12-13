# Things from files

People bring things of their own into the world, so far from `.glb` files. [Playing](Playing.md#things-of-your-own)
says how it looks to them. This page says what happens to the file.

## From the file to the world

1. **On the device.** `PreviewFile` reads the file and only its owner sees it. `PackedImport` then
   turns it into two sorts of files: one for the shape (`ModelFile`, see
   `schemas/models/ModelFile.fbs`), with the simpler levels that the file brings, up to six in all,
   and pages of 1024 points and less on
   which its pictures lie side by side (`PackMaker`). Models with equal pages share them.
2. **On its way.** Only "Finish import" sends anything. Each file is named by the SHA-256 of its
   content, so what the world has is not sent again, and what was interrupted goes on where it
   stopped. The pages go first and the shape last. "Cancel" leaves nothing: files that no model
   names are removed after a day.
3. **On the server.** The device is a stranger to the server. `FileCheck` reads every number of the
   file again, `FileThread` looks whether all pages are there, and the office of the land asks
   whether this person may (`ModelCommands`).
4. **In the inventory.** The item has the name of the file, its size, its triangles and its SHA-256.
   It can be placed, copied and given away like any other. "Put it in front of me" places it.
5. **On land.** It is a thing with the [rights of the place](Things.md#who-may). It is never
   stretched, only made larger or smaller. For whoever bumps into it, it is a box.
6. **For everyone near.** A device that meets a model for the first time asks for its files and keeps
   them on its own disk (`ImportedModels`, as much as the system
   gives to what can be fetched again, and the system may empty it). Until they are
   there it shows a box of the same size. Equal models are drawn together (`PackedPass`).

## What the world takes

| | |
|---|---|
| The file that the app opens | 256 MB |
| Triangles of one model | 50,000, as no square of land carries more. Its file may name up to 300,000 |
| Its materials | 256 |
| Its shape, after packing | 12 MB |
| Its pages | 32, each up to 1 MB |
| Its longest side | 1 cm to 100 m when it is imported, 64 m as a thing |
| Things on 32 x 32 m of land | 100, with 50,000 triangles together, see [Things](Things.md#who-may) |
| Imports of one person, in all and in a day | no limit |
| Files of everyone together | no limit but the disk |
| `VW_FILES_UNUSED_DAYS`, until a model goes that no one has or placed | 7 |
| `VW_FILES_KEEP_FREE_GB`, what stays free on the disk for the database and all else | 15 |

The limits of one file are in `ImportLimits.hpp`, and the app says which of them a file does not keep
before anything is sent. The names are settings of the server, see [Server](Server.md#what-people-import). When the disk has
no more than that free only new imports stop: everybody hears why, and the world goes on. Who runs a
small world of their own can set limits: `VW_FILES_PERSON_MB`, `VW_FILES_PERSON_PER_DAY` and
`VW_FILES_GB`. Without them there are none.

Files travel as fast as the line takes them. Movements and voices have a way of their own and never
wait behind a file.

## What it weighs

The server gives every model a weight, a whole number of the costs of keeping and showing it:
`ModelWeights::of` adds up the new bytes, the triangles and the materials. Pages that are already
in the world weigh nothing. The weight lies beside the model in the table `imported_models`, and
nothing depends on it so far.

## Against misuse

- The first person who brought a model stays on record with the day. When they remove their
  data, only their name goes.
- Those who run the world can look at what somebody brought and take a model away for good, see
  [Database](Database.md#reports). Then everybody sees a box, and nobody can import the same file
  again.
- Everybody can hold on a thing of somebody else and choose "Report" or "Block" with the name of
  its owner. The report names the file and who brought it.
- Hiding all that a person put on land hides their models as well.
- Who blocked somebody sees boxes where that person's models are, whoever placed them.

## If the files are lost

They lie in `VW_FILES_DIRECTORY`, beside the database, and the copies of the database do not have
them. After a loss every thing is still where it was, as a box, and looks right again as soon as
one person imports the same file once more: the same file has the same name. Whoever does not want
to rely on that copies the folder too. No file in it ever changes, so a copy of what is new is
enough, such as `rsync --ignore-existing`.

## Not there yet

Simpler levels for a file that brings none: such a model is drawn in full from any distance. Other
formats, pictures that glow, movements, taking part in collisions with the true shape, and getting the file back
out of the world.
