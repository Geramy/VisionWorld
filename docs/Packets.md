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
| `Chat` | `0x20`-`0x2F` | Text messages | |
| `Voice` | `0x30`-`0x3F` | Live audio, mute state | |
| `Friends` | `0x40`-`0x4F` | Requests, presence, blocking | |
| `Groups` | `0x50`-`0x5F` | Groups, roles, states, countries | |
| `Meetings` | `0x60`-`0x6F` | Rooms, seats, invites, leader controls | |
| `Land` | `0x70`-`0x7F` | Cities, parcels, terraforming, land rights | |
| `Objects` | `0x80`-`0x9F` | Placing, editing, sizing, object rights | |
| `World` | `0xA0`-`0xAF` | Terrain chunks, water, weather, time | |
| `Market` | `0xB0`-`0xBF` | Inventory, listings, purchases | |

Ids `0xC0` and above are free.
