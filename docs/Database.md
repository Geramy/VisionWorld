# The database

PostgreSQL 16 or newer keeps who owns land, who may do what there, what stands on it, people with
their devices, friends and groups, and what they have in their inventories. `projects/VWStorage` talks to it through libpq, and is
built only where libpq is installed.

A server keeps land in the database that `VW_DATABASE_FILE` or `VW_DATABASE` names. With
neither it keeps land in memory and says so in its log: all of it is gone when the server
stops. If the database is named but cannot be loaded, the server does not start.

## Tables

`projects/VWStorage/migrations` holds them, with the reasons. One request that changes
land is one transaction. To add or change a table, write the next numbered file and
raise `SchemaUpdate::kVersion`. Never edit a file that ran anywhere: the update notices
it and stops.

```sh
vw_database update projects/VWStorage/migrations   # safe to repeat
vw_database version
```

The server never changes tables itself. It stores and loads nothing until they have the
version it was built for. `tools/deploy/replace_world.sh` does all of it: it stops the server,
keeps the tables as they were, updates them and starts the new server. If no player gets in,
the old server comes back with its old tables. Make a backup before.

- Ids are 64-bit and never used again: 16 bits for the number of the server that gave
  it out, then a count. As `bigint` the highest look negative.
- Times are whole seconds since 1970. An empty end means for good.
- `tiles` is 512 bytes: a bit for each 16 m tile, row after row along z, the lowest x in
  the lowest bit.
- `cities` says where a city lies on the planet: its middle at the level of the sea, in
  1/65536 m from the planet's centre, and the direction in which its -z points. No two lie
  on the same ground. `CityPlacing` decides that, and a server asks it once more inside the
  transaction that founds a city, for what another server may have given away.
- The numbers of `Action`, `Deed`, `RoleId`, `RegionKind` and the kinds of subject are
  stored, so never change what one means.
- `things` keeps the place of a thing in its city, not in the world: 1/65536 m from the
  city's lowest corner, with y from the sea. `things_at_home` has the same columns. A thing
  that someone else sent home goes there, with the place where it stood.
- The numbers of `Shape` and `Material` are stored too.
- `identities` says which key proves who someone is. `devices` gives no rights; it shows
  when a suspended person comes back on the same headset.
- Owners, founders, subjects and the log name people who may be no more.

## Inventories

An inventory is not loaded at the start but when its owner comes, and it changes apart from
the land, over a connection of its own.

- `inventory_entries` is a tree of folders and items. Nobody stores the folders that
  everyone has; their numbers, below 100, are in `VWShared/Inventory/HomeFolders.hpp`.
- What is in an item lies in `contents` under its SHA-256, once for all who have the same.
  It goes when the last item that names it goes. The server clears what is left when a person
  is removed, and when it starts.
- `gifts` and `gift_entries` hold what waits for a friend's yes or no. It belongs to neither
  inventory then, so that giving, taking and refusing each change only one of them. What may
  not be copied leaves its giver at once, and comes back when it is refused.
- One request is one transaction, which leaves a new version and a random `mark` in
  `inventories`. A server that changes an older version gets `Overtaken`, and loads the
  inventory of that person again.

## When something is stored

- A change is true for players once it is on disk. Until then only the person who asked
  waits, and nobody else can get the same land.
- While the database is gone, the world goes on. Up to 1,000 changes wait in order; then
  new ones are refused as `Busy`. A server that stops before the database is back loses
  those that wait, of which nobody was told that they were done. It waits 10 s for that.
- If a change cannot be stored, it and all that were built on it are undone, and their
  senders are told `NotStored`.

## Messages that wait

`mail` holds messages to friends and groups until they were read, one row for each reader,
for at most 30 days. `MailRoom` works with it on a thread and a connection of its own, so
neither a slow disk nor a full queue holds up the world or changes to land.

- The writer hears "sent" once it is stored. If it cannot be stored, they are told that at once.
- What was said to those nearby is stored nowhere.
- The table is `UNLOGGED`, and the backups leave it out: a copy must not keep for weeks what
  the server promised to forget. Whoever runs `pg_dump` by hand has to say
  `--exclude-table-data=mail`.
- The price: PostgreSQL empties it after a crash of its own, or of the machine. Stopping it
  or the world properly, or killing the world, loses nothing.
- Reports of problems never quote PostgreSQL there, as its words can repeat a message. Its own
  log must not either: `install_server.sh` sets `log_error_verbosity = terse`,
  `log_parameter_max_length_on_error = 0` and `log_statement = none` for the user of the
  service, or prints the commands when the database is on another machine.

## Reports

People can report what someone wrote. `vw_database reports` prints them, danger first, and
`vw_database close-report <number>` forgets one that was dealt with. After 90 days the
server forgets it by itself. These tables are in backups like the land.

A report holds up to 10 messages. The server keeps none that was read or said nearby, so
they come from the headset of the one who reports. Each carries a seal, made with a key
that only the running server has. It covers who wrote what to whom, where and when. Messages with a
wrong seal are left out, so nobody can invent any. Keys change every 24 hours and the
last one is kept: a message can be proven for one to two days, and not after the server
has started again.

A report about a thing has its number and its owner instead. When it was made from a file, the
report also has the name of the file, its SHA-256, and the person who first imported it. All
of that comes from the books of the server and not from the app. The commands that send the
thing home, hide everything of its owner or take the file away are printed with it.

`vw_database suspend <person> <days|for-good>` keeps someone out, and `vw_database allow
<person>` lets them in again. The number of the person is in the report. Both write down an
order for the running server, which looks every 5 seconds, sends the person away and
forgets the order. Their app says for how many days they have to stay away. What they own
stays theirs.

What someone built works the same way: `vw_database things <person>` lists it with numbers and
places, `vw_database hide-things <person>` hides all of it and `vw_database show-things
<person>` shows it again. `vw_database take-thing <number>` sends one thing home to its owner.
`vw_database models <person>` lists what someone imported, and `vw_database take-model <name>` takes
one away from everybody, for good, see [Things from files](Imports.md#against-misuse).
[Things](Things.md#who-may) says what that means.

## When somebody removes their data

The app asks, and the server deletes in one transaction the person, their keys, devices,
friendships, blocks, memberships, inventory and gifts, and what others' land says about them.
Then go their waiting messages, their own reports and what was in their items. Should the
server stop between the two, it does the rest within 10 minutes of the next start.

- What others took from them stays with the others. Its `maker` becomes 0.
- What waited for them and may not be copied goes back to the friend who gave it.
- `land_log` keeps the number, which nobody gets again. So do reports about the person until
  they are closed, at most 90 days.

`RemovedPersonTest` looks for what is left in every table, also in one that is added later.

## Several servers

Each needs its own `--server-number`. The versions of rows make sure that of two servers that
change the same city, group or person only the first succeeds. The other gets
`Overtaken`, loads everything again and can be asked once more. If two run with the same
number, the one that started last wins and the older can store nothing any more.

Not solved yet: a server learns what another changed only when it is overtaken or
starts again. Until it hears of changes by itself, give each city to one server.

The limit on free cities for each headset and each hour counts what the server knows, so
two servers together can give out a few more.

## Reaching it without a password

On one machine use PostgreSQL's Unix socket and peer authentication, where the system
vouches for the user of the service and no password exists:

```sh
sudo -u postgres createuser vision-world     # the user that the service runs as
sudo -u postgres createdb --owner vision-world vision_world
```

The address `host=/run/postgresql dbname=vision_world` goes into `VW_DATABASE`. From
another machine add `sslmode=verify-full` and put the address with its password in a
file that only the service can read (mode 600, or systemd's `LoadCredential`), named by
`VW_DATABASE_FILE`. A file that others can read is refused, and the address is never
logged. PostgreSQL must not listen on a public address.

## Testing

```sh
python3 tools/database/database_check.py build/release/projects/VWStorage --gone 30 --cities 4096 --things 100
```

This starts a PostgreSQL of its own, kills it, freezes it, kills the world while it
writes, checks that nothing promised was lost, and removes it all. It uses Docker with
the image `postgres:16`, or else installed programs. The test suite runs a shorter one
as `Database.RealPostgres`, and skips it when neither is there.

## Backups

`tools/deploy/backup_database.sh` makes an encrypted copy on the server each hour, and
`tools/deploy/fetch_backup.sh` fetches the newest onto a second machine. Both keep the copies
of 48 hours and one a day for 14 days. Losing the server costs at most what changed since the
last fetch, so up to about 80 minutes. The page "Remove my data" in the app and
[Privacy](Privacy.md) name the 14 days. Before that number grows, an app with the new one has to
be out.

Nobody on either machine can read a copy: they only have a certificate. Its private key is
made somewhere else, and is needed only to restore. Keep it in two places, and its password
in a third. Without them every copy is worthless.

```sh
openssl genpkey -algorithm RSA -pkeyopt rsa_keygen_bits:3072 -aes-256-cbc -out key.pem
openssl req -x509 -new -key key.pem -subj "/CN=vision-world backup" -days 7300 -out certificate.pem
```

1. On the server, as root: `backup_database.sh --install certificate.pem`.
2. On the second machine: make an SSH key without a password, only for this.
3. On the server: `backup_database.sh --let-fetch key.pub`. That key can read the newest copy
   and do nothing else.
4. On the second machine, each hour from `crontab`: `fetch_backup.sh`. When no new copy came
   for 3 hours, there is a file `NO-NEW-COPY` beside the copies. Nobody is told by itself.

### Restoring

```sh
openssl cms -decrypt -inform DER -binary -in newest -inkey key.pem |
  pg_restore --dbname vision_world --exit-on-error --single-transaction
```

The database has to be new and empty, with its user `vision-world`. Then:

1. Start the world server with a number that was never used (`--server-number`). The old one
   could give out ids again that people already saw.
2. Before it opens, remove everybody again who removed themselves after the copy was made.
   `SELECT at, about FROM land_log WHERE deed = 13` in the lost database, if it can still be
   read, gives the time in milliseconds since 1970 and the person. **Not solved yet:** there
   is no command to remove a person from outside the app.
3. Messages that waited to be read are gone.

Try a restore each month. A backup that was never restored does not count. The last one, on
2026-12-13, had 4,096 cities and 2,000 people and took a second.

Make one more copy before each update of the tables, with `backup_database.sh` alone. The
server's own keys are not in the database and need a backup of their own, see
[The server](Server.md).
