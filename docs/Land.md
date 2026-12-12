# Owning land

`VWLand` holds the rules, `VWStorage` keeps the results, and `VWServer/Ownership` brings
both into a running world. [The database](Database.md) describes storage.

## Who someone is

A person is a key that moves between their headsets, shown with `VWPersonProofPacket`
before `VWHelloPacket`. A headset has a key of its own, which the tunnel proves. Someone
without a proof is a guest: they see and walk, and own nothing. Plain sockets prove
nothing, so there everyone is a guest.

To try owning land without a tunnel there is `vw_trusting_server`, a program of the tests.
It believes whatever name the app or a bot gives (`SocketVisitor`), and so it listens only
on this machine or a home network, and uses a database only when nobody else can reach it.

`VWWelcomePacket` and `VWPlayerJoinedPacket` carry the `PersonId` that requests name.

## Asking

| From the app | |
|---|---|
| `VWLandRequestPacket` | Claim a city, split, merge, give away, make a road, give rights, ban |
| `VWGroupRequestPacket` | Found a group, invite, join, remove, change a role, dissolve |
| `VWLandQuestionPacket` | What can I do with the land at this place? |

A request has a number, and gets one `VWLandAnswerPacket` with that number once it is
stored, or at once with the reason why not. The server takes 60 requests in a row from a
person, then one each second.

A question gets a `VWLandFactsPacket`: what the land is, and what this player may do with
it. The server finds out by trying the requests without storing them, so the two cannot
disagree. It still checks a request when it comes.

The server tells on its own, whenever it changes:

| To the app | |
|---|---|
| `VWOwnLandPacket` | All land of the player and their groups, anywhere |
| `VWOwnGroupsPacket` | Their groups and invitations |
| `VWCityPacket` | Who owns what in the city they are in and the eight around it, at most once a second for each |
| `VWLandRightsPacket` | What they may do where they stand |
| `VWEntryRefusedPacket` | The land does not let them in |

In the app, `WorldClient::known_land()` has all of it.

## Who may enter

New land is open to visitors. To close it, give `Everyone` the right to do nothing there,
and then give `Enter` to those who may. Roads and the sky above the highest building are
always open.

The server takes no step from open land onto closed land, and nobody travels onto it.
Whoever is inside when it closes can walk out for 10 seconds. Then the server puts them
on the nearest open land, or at the spawn.

## Free cities

Settings of the server; 0 means any number. They count cities that still exist.

| Option | Usually |
|---|---|
| `--free-cities-per-person` | 1 |
| `--free-cities-per-device` | 1 |
| `--free-cities-per-hour`, in the whole world | 10 |

Nobody can claim the city with the spawn.

A city remembers the shape that the natural ground had when it was claimed
(`City::ground`, `OwnershipRules::ground`). A later world with other hills must leave that
ground as it is.

## Friends and blocks

They are stored and answered in the same order as changes to land.

- Both must agree. Nobody can ask a stranger: only people in view, or in the same group.
- Friends see whether someone is in the world. Where they are, and whether one may come to
  them, is each person's own choice, for all friends and for one. At first it is neither.
- A block ends the friendship. The blocked person can tell it neither from an answer nor from
  the time that it takes: to them it looks as if the friendship ended, or as if their
  request waits.

## Not there yet

Selling, limits on heights, making new roles, and states and countries exist in
the rules, but no packet asks for them. The app cannot read back whom land lets in.
