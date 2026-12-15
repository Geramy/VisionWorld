# Things on land

People put things on land: five shapes in seven materials and any colour, and what they bring
[from files](Imports.md). A thing has a number, a form, a place with a turn, and an owner.

## What is kept

| | |
|---|---|
| `ThingForm` | Shape, material, colour and size, from 1 cm to 64 m on each side. For something from a file also its `ModelForm` |
| `ThingPlace` | From the lowest corner of the city, in 1/65536 m, with y from the sea |
| `ThingTurn` | Four numbers of 16 bits |
| `Hold` | `Fixed` (solid, blocks walkers), `Loose` (physical rigid body in `LooseWorld`), or `Phantom` (fixed, walk-through) |

A place is never kept as a place in the world. `CityFrame` is the only way from one to the
other, so the world may change its shape and the things stay where they are in their city.
The material says how heavy, rough and bouncy a thing is, for the day when it can be
pushed.

## Who may

`ThingRules` decides, with the rights of [the land](Land.md) under the whole thing:

| To | one needs |
|---|---|
| place something | the right to build, on every piece of land that it stands on |
| change one's own | the same, where it goes |
| move what is not one's own | the right to move objects, on the land where it is and where it goes |
| take away what is not one's own | the right to manage the land. The owner of the thing gets it back |

Anyone may take their own things away, at any time. When a right ends, what was built stays.
When land gets another owner, the things of the former owner go back to them, and those of
others stay. When it is left without an owner, all go back. When people have their data
removed, all that they built goes, also on the land of others.

Those who run the world can hide all that a person put on land. Then nobody sees it, the person
can place and change nothing and only take their own things away. Nothing is lost: shown again,
all stands where it stood, and until then it counts for what fits on the land. They can also
take one thing away, which goes back to its owner. See [Database](Database.md#reports) for the
commands.

For each square of 32 m there may be 100 things with 50,000 triangles, and nothing may stand
higher above the ground than the land allows.

## By hand

The hammer in the row of buttons lists the shapes, and one that is picked stands on the ground
before the player. Who holds still on land where they may build finds the same under "Build
here". Holding still on a thing shows what can be done with it. "Move", "Turn" and "Size" put
it in the player's hand: each pinch that drags changes it, and a tap lets go of it. What lies
on the ground or on another thing stays there while it is moved, until the hand lifts it by
more than 6 cm (`ThingRest`). The player
sees their change at once and others see it when the hand opens; if the server refuses it, it
is taken back and a sentence says why (`ThingDesk`, `OwnChanges`).

Equal shapes are drawn together (`ThingPass`). `SceneList` finds what is in view, and takes the finest
level of a shape whose triangles still cover 8 pixels.
`vw_frame_times` measures it at the stop "town".

Things up to 24 m wide cast a soft shadow on the ground (`ThingShadows`), but none on each other.

"Take back the last change" on the page of the hammer undoes what the player placed, changed
or took away during the visit, the newest first (`BuildHistory`). The app asks the server for
the opposite, so the same rights decide. What someone else changed since stays as it is.

## What travels

`VWThingRequestPacket` asks to place, change or remove one thing, and gets a
`VWLandAnswerPacket` like any request about land. People can build up to 256 m from where they
stand, 60 things in a row and then 5 each second.

`VWThingsPacket` tells everyone within 512 m what stands in a square of 128 m: all of it when
they come, and afterwards only what changed. A change is told once it is stored.

## A town that a tool builds

`TownPlan` works out a small town of about 2,700 things: a gate, streets with lanterns, 31 houses that one can
walk into, a square with a fountain and a market, trees, and a place to look at the sea. It stands in the west
of the city east of the start, 520 m from where people arrive. They walk there, or jump there on the large map.

`TownBuilder` joins like a player and places the town piece by piece with the same requests, rights and limits as
everybody. So it takes about nine minutes. Nobody can claim less than a city, so it claims the city, makes the
256 x 224 m of the town a parcel, and gives up the rest at once (`TownLand`). Anybody can claim that rest then. It compares what stands with the plan first:
started twice, it changes nothing, and after a change of the plan it only does the difference.

```sh
build/release/projects/VWBot/vw_trusting_server --each-second 1000 &
build/release/projects/VWBot/vw_town --port 7777 --each-second 1000 --do build
build/release/projects/VWBot/vw_town --port 7777 --each-second 1000 --do remove    # all its things
build/release/projects/VWBot/vw_town --port 7777 --each-second 1000 --do leave     # and the land, too
```

In a world of the Nexus network it is `vw_town_nexus`, with `--desk`, `--desk-key` and `--data FOLDER`. **Keep
that folder:** in it is the person who owns the town, and nobody else can change it or take it away. Whatever others
put into the city stays, and the builder does not touch it.

The plan is in metres inside a city, so it can stand in any other that is level enough.

## Not there yet

A look at someone's thing while they still move it in edit mode.
