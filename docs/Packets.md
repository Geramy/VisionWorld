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
