# Packets

Every packet lives in the folder of its category, with the same category name in
all four places:

```
schemas/<category>/<Name>.fbs
projects/VWShared/include/VWShared/Packets/<Category>/VW<Name>Packet.hpp
projects/VWShared/src/Packets/<Category>/VW<Name>Packet.cpp
projects/VWShared/tests/Packets/<Category>/VW<Name>PacketTest.cpp
```

`Packets/Core` holds the base classes and the dispatcher, never a packet.

## Categories

A category owns a range of packet ids. Make its folder when you add its first
packet.

| Category | Ids | For | Exists |
|---|---|---|---|
| `Session` | `0x01`-`0x0F` | Joining, leaving, version checks | yes |
| `Movement` | `0x10`-`0x1F` | Position, hands, scale, flying | yes |
| `Chat` | `0x20`-`0x2F` | Text messages | yes |
| `Voice` | `0x30`-`0x3F` | Live audio, mute state | yes |
| `Friends` | `0x40`-`0x4F` | Requests, presence, blocking | yes |
| `Groups` | `0x50`-`0x5F` | Groups, roles, states, countries | yes |
| `Meetings` | `0x60`-`0x6F` | Rooms, seats, invites, leader controls | |
| `Land` | `0x70`-`0x7F` | Cities, parcels, requests to terraform, land rights | yes |
| `Objects` | `0x80`-`0x9F` | `0x80`-`0x8F` placing, editing, sizing, object rights; from `0x90` on what people hold and throw | yes |
| `Terrain` | `0xA0`-`0xA7` | The shape of the land and water | yes |
| `Weather` | `0xA8`-`0xAF` | Clouds and wind | yes |
| `Inventory` | `0xB0`-`0xB7` | Folders and items of a player | yes |
| `Market` | `0xB8`-`0xBF` | Listings, purchases | |
| `Transport` | `0xC0`-`0xCF` | Keeping a connection working; `SocketTransport` handles them itself | yes |
| `Looks` | `0xD0`-`0xD7` | What people look like | yes |
| `Neighbours` | `0xD8`-`0xDF` | Whose devices exchange voices and movements, and passing them on | yes |
| `Files` | `0xE0`-`0xE7` | Large files in both directions, in pieces, each named by its SHA-256 | yes |

Ids `0xE8` and above are free.

## On the wire

A player has one TCP connection and one UDP path, both to the same server port.

- TCP carries each frame after its length, a little-endian 32-bit number.
- The server's first frame is `VWUdpTicketPacket`, 128 random bits.
- Every datagram, in both directions, is that ticket followed by one frame. The
  receiver ignores datagrams with an unknown ticket.
- The player is connected once the server has seen the ticket in a datagram. The
  client then sends `VWKeepAlivePacket` every second and the server answers it.
  Whoever hears no datagram for 10 seconds gives up.
- In the Nexus network the client then asks with `VWWorldQuestionPacket`, and goes on
  only if `VWWorldProofPacket` shows that the owner of the world let this server run
  it. Until then it reads nothing else and says nothing about the player.

## A second jump

Protocol 15 adds the UDP movement packet `0x16`. It carries the ordinary move, how long the
first arc lasted before the second press, and the time since that press, in milliseconds. The client sends this form during the extra
arc, so losing the first datagram does not lose the jump. The server admits at most one extra
arc per flight, bounds it from the land and the ordinary jump, and uses the usual movement
sequence to ignore duplicates and older moves. The ordinary move keeps its existing layout.
The joining version check refuses older clients and servers.

## In-world scripts and AI helper

Protocol 16 adds the TCP object packets `0x88` (`VWScriptRequestPacket`, client → server) and
`0x89` (`VWScriptStatePacket`, server → client). Only an object's owner may load, check, save and
run, stop, undo, or ask the server's AI script helper about a placed thing's Luau script. All AI
requests run on the world server using a server-only bearer token; no API keys ship in client apps,
and AI drafts are returned for review and never auto-published.

## Companions

Version 17 adds the TCP `CompanionRequest` packet at `0x0A`. An action of `1` places the
sender's companion and `0` dismisses it. The server obtains the owner from the connection.
`PlayerJoined` marks a companion as belonging to the receiver or to someone else.

## Clickable mesh parts, attached animations, seats, menus & hand controls

Additive TCP object packets `0x8A` (`VWThingClickPacket`, client → server) and `0x8B`
(`VWThingAnimPacket`, server → client) carry player interactions targeting a placed object's
1-based named mesh part / vertex group (`part_id`, `part_name`), optional script menu/control
actions (`action`, `value_x`, `value_y`), and broadcast active attached GLB animation clips,
procedural part transform overrides, per-part non-solid collision masks (`disabled_parts_mask`),
script-defined quick-tap interaction menus (`menu_options`), multi-seat chairs with live occupant
IDs (`seats`), and physically grabbable headset hand-control parts (`controls`). All new fields
are optional trailing FlatBuffers table fields, keeping protocol version `17` backwards-compatible;
older clients safely ignore `0x8B` without disconnecting.

## Who hears of whom, and how often

30 times a second, for all who are within 256 m:

| Who | Told every |
|---|---|
| You yourself | step, also when nothing changed |
| Nearer than 16 m, 32 m, 64 m, and further | 1, 2, 4 and 8 steps |
| Whoever stands within 5 mm and 1 degree since 20 steps | 10 steps |
| Heads and hands nearer than 8 m, 20 m and 40 m, when they are new | 3, 5 and 10 steps |

- With too many for the size that fits, all wait longer, but nobody more than 20 steps.
- Whoever comes into view, jumps or begins to move is told of at once. After standing the first
  news still says where they stood, and the next one where they are. An app should not take the
  silence before it for a slow network.
- `Turns` keeps the others of each player in rows, one for each pace. Only those in front are looked
  at, so one more person costs the others little. `InterestGrid` says who comes to another cell of 32 m.
- All datagrams of a step leave together, and many of them in a thread beside it (`Outbox`).
