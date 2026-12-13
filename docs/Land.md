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

## Where a city lies

The planet has no grid of cities. A city is a square of 1,024 m that somebody founds where they
stand, anywhere on the ball, also at a pole. Inside, it is flat: streets and walls are straight,
and its tiles of 16 m are the same everywhere. The planet bends 9 cm away from it at the middle
of a side.

- On free ground it looks north, with its founder in the middle.
- Beside a city it closes up to that one without a gap, so streets can go on.
- Where the rest of the ground is too narrow for a square, nobody can found one
  (`NoRoomForCity`).

`CityPlacing` is the only place that knows this rule. `CityPlace` names a city by its middle and
the way it looks, and `CityIndex` finds the cities near a place.

## Asking

| From the app | |
|---|---|
| `VWLandRequestPacket` | Claim a city, rename it, split, merge, give away, make a road, give rights, ban, let go |
| `VWGroupRequestPacket` | Found a group, invite, join, remove, change a role, dissolve |
| `VWLandQuestionPacket` | What can I do with the land at this place? |
| `VWLandAccessQuestionPacket` | Who may do what on this land, and who is banned? |
| `VWCityUsesQuestionPacket` | Which cities lie within so many metres of this place? |

A request has a number, and gets one `VWLandAnswerPacket` with that number once it is
stored, or at once with the reason why not. The server takes 60 requests in a row from a
person, then one each second.

While the database is slow or away the answer waits, and the world goes on. The server
tries until the change is stored, so an answer says what is true:

- "Done" comes only after the change is on disk. Nothing that was answered is lost.
- Until then the land is kept for who asked first. Others hear that it is taken, and the
  same claim again hears `AlreadyOwner`. A change whose answer from the database got lost is
  not stored twice (`PostgresLandStore::explain_lost_seat`).
- Who leaves before the answer finds the land in `VWOwnLandPacket` the next time.
- Only a server that dies, or stops while the database stays away, loses what it has not
  answered yet. Then the land is free, as before.
- When 1,000 changes wait, new ones get `Busy` at once.

The app should say that it is still saving when no answer came after a few seconds.

A question gets a `VWLandFactsPacket`: what the land is, and what this player may do with
it. The server finds out by trying the requests without storing them, so the two cannot
disagree. It still checks a request when it comes.

A question about access gets a `VWLandAccessPacket`. Only the owner and those with the
right to manage get the list; others get a refusal. It is not sent again by itself, so ask
after each change.

A question about many cities gets a `VWCityUsesPacket` with the place of each and one byte: partly
free (its owner left, and the rest can be claimed), owned, or kept for all. All other ground is
free. It is for the large map, which asks again every five seconds while it is open (`CitySurvey`). The app adds its own land from `VWOwnLandPacket`
(`CityMap`).

The server tells on its own, whenever it changes:

| To the app | |
|---|---|
| `VWOwnLandPacket` | All land of the player and their groups, anywhere |
| `VWOwnGroupsPacket` | Their groups and invitations |
| `VWCityPacket` | Who owns what in the cities within 2,200 m, at most once a second for each |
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

## Letting land go

`LetGo` gives land up for good, and nobody gets anything for it.

- A parcel becomes part of its city again and belongs to whoever holds the city.
- What is left of a city has no owner until someone claims the city. Parcels of others in
  it stay theirs. While there are any, the city still counts as the free city of whoever
  claimed it.
- When nobody owns anything in a city any more, the whole city is free again.

The server asks twice, whichever app it is. The first request is refused with `AskedOnce`.
The same request does it when it comes 1 to 30 seconds later and the land has not changed
in between, so a double tap or a packet sent twice loses nothing. Afterwards only a new
claim, or a gift from the new owner, brings the land back.

**What stands on it.** The ground stays as people shaped it. Rights and bans on the land
end at once. [Things](Things.md) of the former owner, and all when nobody owns the land
afterwards, go back to the belongings of their owners. They are never deleted or left to the
next owner of the land.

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

Selling, limits on heights, making new roles, and states and countries exist in the rules,
but no packet asks for them.
