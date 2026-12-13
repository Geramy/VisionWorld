# The database

PostgreSQL 16 or newer keeps who owns land, who may do what there, and people with
their devices, friends and groups. `projects/VWStorage` talks to it through libpq, and is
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
version it was built for. Stop it, make a backup, update, and start the new one.

- Ids are 64-bit and never used again: 16 bits for the number of the server that gave
  it out, then a count. As `bigint` the highest look negative.
- Times are whole seconds since 1970. An empty end means for good.
- `tiles` is 512 bytes: a bit for each 16 m tile, row after row along z, the lowest x in
  the lowest bit.
- The numbers of `Action`, `Deed`, `RoleId`, `RegionKind` and the kinds of subject are
  stored, so never change what one means.
- `identities` says which key proves who someone is. `devices` gives no rights; it shows
  when a suspended person comes back on the same headset.
- Owners, founders, subjects and the log name people who may be no more.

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
- The table is `UNLOGGED`: it is not in PostgreSQL's journal, and so in no backup that
  pgBackRest makes, and not in what can be restored. A backup must not keep for weeks what
  the server promised to forget. `pg_dump` does take it along unless it is told
  `--exclude-table-data=mail`.
- The price: PostgreSQL empties it after a crash of its own, or of the machine. Stopping it
  or the world properly, or killing the world, loses nothing.
- Reports of problems never quote PostgreSQL there, as its words can repeat a message. Its own
  log must not either: `install_server.sh` sets `log_error_verbosity = terse`,
  `log_parameter_max_length_on_error = 0` and `log_statement = none` for the user of the
  service, or prints the commands when the database is on another machine.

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
python3 tools/database/database_check.py build/release/projects/VWStorage --gone 30 --cities 4096
```

This starts a PostgreSQL of its own, kills it, freezes it, kills the world while it
writes, checks that nothing promised was lost, and removes it all. It uses Docker with
the image `postgres:16`, or else installed programs. The test suite runs a shorter one
as `Database.RealPostgres`, and skips it when neither is there.

## Backups: a plan, not set up

For one server. Losing the machine should cost minutes of changes, never more.

1. **[pgBackRest](https://pgbackrest.org) to a Nextify S3 bucket.** A full backup each
   Sunday, a smaller one with the differences every other night, and PostgreSQL's
   journal (WAL) all the time with `archive_timeout = 60`, so that any moment can be
   restored and at most about a minute is lost. Keep 4 weeks.
2. **Encrypted before it leaves** (`repo1-cipher-type=aes-256-cbc`). Keep the passphrase
   and the S3 keys in a file that only `postgres` can read, and a copy of the passphrase
   away from Nextify. Without it every backup is worthless.
3. **A bucket in another region than the server**, with keys for that bucket only. Turn on
   versioning or object lock if it has them, so that someone on the server cannot delete
   old backups.
4. **Before each table update**: one more backup, by hand.
5. **Restore it every month** on an empty machine, run `vw_database version`, start the
   world on it and compare the number of cities. Write down how long it took. A backup
   that was never restored does not count.
6. **Alarm** when the last backup is older than 26 hours or the journal older than 10
   minutes (`pgbackrest info --output=json`), and when the disk is 80 % full: PostgreSQL
   keeps its journal until it is archived, and stops when the disk is full.

After a restore to an earlier moment, start the server with a new number, never the old
one. The old one could give out ids again that people already saw.

To check first: whether Nextify S3 works with pgBackRest, has versioning or object lock,
and what it costs. Nextify's guides did not say on 2026-12-11. Nextify also makes
snapshots of whole disks; they are a quick way back after a bad update, but they are kept
by the same provider and go back only to when they were made.

The server's own keys are not in the database and need a backup of their own.
