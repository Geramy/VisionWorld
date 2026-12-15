# Code style

## Where things go

```
schemas/<subject>/<Name>.fbs
projects/<Project>/include/<Project>/<Subject>/<Name>.hpp
projects/<Project>/src/<Subject>/<Name>.cpp
projects/<Project>/tests/<Subject>/<Name>Test.cpp
```

| Project | Holds |
|---|---|
| `VWShared` | Everything the client and server must agree on: ids, packets, transport, world rules |
| `VWNature` | Makes the land that nobody has changed: the same seed always gives the same land. The server uses it, and the app while it has no server |
| `VWPhysics` | Everything that has weight. Knows nothing of the server or the apps. See [Physics](Physics.md) |
| `VWLoose` | Things that people pick up, carry and throw: who holds what, and what each person hears of it. The server and the devices run the same |
| `VWScripting` | Sandboxed server-side Luau scripting runtime with physics and worn-item player controls |
| `VWClientCore` | A player's side of the game without graphics, used by the app and the bots |
| `VWVoice` | What people say: packing it, sending it, and playing it evenly, without any microphone or speaker |
| `VWNexusNet` | Joining the Nexus network, the transport through its tunnel, the keeper of the players' group and the desk for new players |
| `VWLand` | Who owns which land and who may do what there: rules only, without networking or a database |
| `VWInventory` | What people have, in folders, and what they may do with it: rules only, like `VWLand` |
| `VWStorage` | Keeps land and inventories in PostgreSQL. See [The database](Database.md) |
| `VWServer` | The Linux application server |
| `VWBot` | Players without a headset, for tests |
| `VWClient` | The Apple Vision Pro app, and the drawing that all apps share |
| `VWScreen` | What the apps for Mac, iPhone and iPad share: a view onto the world, keys, mouse and fingers |
| `VWMac`, `VWPhone` | The apps for the Mac and for iPhone and iPad: windows, input and the first page |
| `VWPairing` | Whether a phone plays by itself or helps the headset |
| `VWFrameTimes` | Draws the app's world on a Mac to measure what each part of it costs the graphics chip |
| `VWScanCore` | Scanning things without any camera: which sides are missing, real size, the finished file |
| `VWScanMaker` | Makes models from photos on a Mac. See [Scanning things](Scanning.md) |

The [README](../README.md) is an overview for people who have never seen the project: goals,
features and links. Instructions go into a page of their own in `docs/`, and the README gets
one bullet that links to it.

## Files stay small

`tools/structure/structure_check.py` runs with the tests and fails when:

- a file is longer than 250 lines;
- a header defines more than one class, or is not named after its class;
- `VWPhysics` includes anything of the other projects except the planet's shape;
- a packet is not in a `Packets/<Category>/` folder;
- a change of the database has a number that is used twice, or one is left out;
- a file sits outside a subject folder, or has a name that is not a plain identifier;
- something in a `Hud` folder, or a shader that draws flat things, uses the place of the
  head in the world. What is fixed in the view has a space of its own, `FlatSpaces::view`.

When a class outgrows its file, split its responsibilities into smaller classes.
Do not raise the limit.

A test that is gone cannot fail. `tools/structure/lost_tests.py <range of commits>` finds
those that a commit took out. If that was the plan, the message names the test.

## Classes

- One class has one job. Keep data private and give it the functions that use it.
- Use a CRTP base (`IName<Derived>`) when the type is known at compile time. The
  public function forwards to `do_name()`, which the derived class keeps private.
- Avoid virtual functions on paths that run every tick or frame.
- Prefer passing in what a class needs over reaching for globals or singletons.

## Names

`PascalCase` types, `snake_case` functions, `member_` with a trailing underscore,
`kConstant`. Packets are `VW<Name>Packet`.
- The app is "Nexus Vision World" wherever a person reads its name. The place people meet in is
  "the world". In code both stay `VisionWorld` and `VW`.

## Packets

Packets are sorted by category; see [Packets.md](Packets.md).

- Derive from `IVWUdpPacket` when only the latest matters, and from
  `IVWTcpPacket` when it must arrive in order. `SocketTransport` sends the first
  kind over UDP and the second over TCP.
- Packets sent many times a second use a FlatBuffers `struct`. Others use a `table`.
- `do_parse` gets untrusted bytes. Check the shape, then check every value.
- Never renumber a `PacketId`, and never change a `struct` that has shipped.
- Add the packet only to the dispatcher of the side that accepts it.

## Comments

Say what a reader cannot see from the code, such as a unit, a limit or a reason.
