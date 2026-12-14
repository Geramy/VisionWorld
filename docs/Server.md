# The server in the Nexus network

Three programs on one machine, each with a user of its own. If somebody breaks into one
that strangers can reach, they get that program and not the group of all players.

| Program | User | Can be reached by | Holds |
|---|---|---|---|
| `vw_keeper` | `vision-world-keeper` | the other two, through a Unix socket; it offers nothing in the tunnel | the key that owns the group |
| `vw_desk` | `vision-world-desk` | everyone, on 8443/tcp | a key that the keeper has signed |
| `vw_server_nexus` | `vision-world` | players, inside the tunnel | an identity that owns nothing |

The keeper asks the system which user is on the other side of the socket. The desk may
have codes for new players and a signature for its key. The world server may have an
invite that places it in the group, and a signature for its key. Nobody else gets
anything. The keeper sets its own limits: 60 codes a minute, and no more world servers
than `--worlds` says (1).

Only the signature of the keeper makes a world server: apps ask for it before they say
anything, and leave if there is none. The keeper signs only for keys that the world
server on this machine named, and removes other devices that stand in its place.

## Installing

1. `tools/deploy/build_server.sh amd64 <directory>` builds the programs, and takes along
   [the planet](Planet.md), which has to lie in `assets-built/planet`.
2. `tools/deploy/install_server.sh <directory> --prepare` on the server installs them and
   starts nothing. The first time, write `--only-from <address>` behind it, or
   `--only-from everybody`. The script keeps that until it hears something else.
3. The same without `--prepare` starts them. The first start makes the group of all
   players, which is a permanent record in the Nexus network.

After that, `tools/deploy/replace_world.sh` puts a newer world server in place, and goes back
to the one before when no player gets in. Land that is in no database is lost each time.

## Who may come, and whether all is well

On the server, as root, from `tools/deploy/`:

- `world_doors.sh <address>` closes the two ports to everyone else at once, and `world_doors.sh
  everybody` opens them again. Whoever is in the group already stays in, and can probably come
  back, as the world server sends to its members first. To stop everybody:
  `systemctl stop vision-world`.
- `watch_world.sh` measures for five minutes and says in one line how it goes. The line begins with
  `LOOK:`, and the program ends with 1, when there were more than 60 new codes in an hour, when the
  group has more than 500 players, when keeper or world use more than half of a core or of the files
  they may open, or when one of the three programs does not run. These are reasons to look and no
  limits: nobody is turned away. It names no person and no address.

`world_doors_check.sh` and `watch_world_check.sh` try both in a container of their own.

## What to back up

| File | If it is lost | If it is stolen |
|---|---|---|
| **`/var/lib/vision-world-keeper/identity.json`** | **The group of all players is gone. Every app needs a new version and every player joins again.** | **The thief owns the group.** Make a new one and a new app. |
| `/var/lib/vision-world-keeper/bans.txt` | Banned players can come back. | Nothing secret in it. |
| `/var/lib/vision-world-keeper/worlds.txt` | Nothing, the world server names itself again. | It has public keys only. |
| `/var/lib/vision-world-keeper/helpers.txt`, `spares.txt` | The machines keep their rights, and the keeper warns. | Public keys only. |
| `/var/lib/vision-world-keeper/helpers.group`, `spares.group` | The keeper finds the two groups by name. | They only name groups. |
| `/var/lib/vision-world-keeper/group.txt` | Nothing, the keeper writes it again. | It only names the group. The keeper stops if the network shows another one in its place. |
| The database, see [Database.md](Database.md) | All land and who owns it. | Who owns what becomes known. |

The first file never changes: copy it once, right after the first start, to a place that is
offline and encrypted. Never mail it or commit it. Copy the bans and the
database regularly.

## What people import

The files lie in `/var/lib/vision-world/files`. There may be as many as the
disk holds. `/etc/vision-world/files` can change the settings, a name and a number on each line, such
as `VW_FILES_KEEP_FREE_GB=15`. All names and what they mean are in [Things from files](Imports.md#what-the-world-takes). The
world reads the file when it starts, and takes nothing new while the disk has less than 15 GB left.

## What may be lost without harm

- `/var/lib/vision-world-desk`: the desk makes a new key and the keeper signs it. If it
  is stolen, somebody who can also redirect players could keep new ones out for up to 30
  days. They could let nobody in.
- `network.json` of the keeper: it finds the network again.
- `/var/lib/vision-world`: the world server makes a new identity. Its old one still has
  the only place in `worlds.txt`, so write its fingerprint into `bans.txt`; the log of
  the server shows it ("World server ..."). The keeper then removes it and gives the
  place to the new one.
  If somebody broke into the world server, stop it before you write its fingerprint into
  `bans.txt`, and start it again only on a clean machine.
  `identity.json` and `network.json` there belong together: if one is lost, remove both.

Players who are banned and world servers that are no more go into `bans.txt`, one
fingerprint on each line and a note behind it. The keeper reads it every 5 seconds.

## Land

`install_server.sh` also installs `vw_database` and the tables of the same version. Put
the address of the database into `/etc/vision-world/database` and run the script again.
A world server whose tables are missing or too old does not start. Then stop it, back up
the database, and run the command that the script prints.

## Moving

Stop and disable all three services. Put the keeper's `identity.json` and `bans.txt` in
the same place on the new machine (owner `vision-world-keeper`, mode 0600) and run
`tools/deploy/install_server.sh` there. Never let two keepers use one identity at once.
Apps know the address of the desk, so give the new machine the old address or name.

## Other machines of the owner

Two more lists lie beside `bans.txt`. Each line is the whole public key of a machine, with
a note behind it. The keeper reads them every 5 seconds.

| List | Group in Nexus | What a machine on it gets |
|---|---|---|
| `helpers.txt` | `World servers` | May run a part of the world, if Nexus shows that it joined as Tier 3 **and** is an admin of this group. The keeper makes it an admin |
| `spares.txt` | `Keepers` | Admin of the group of all players: a spare keeper that stands by |

Both groups lie inside the group of the players. So the keepers are admins of both, a helper
has no say over players or keepers, and players never see a machine among the servers.

1. On the new machine start `vw_machine --place helper` (or `spare`) with `--data` and
   `--founder <public key of the keeper>`. It shows its own public key and waits.
2. Write that key into the list. Write the new list beside the old one and rename it, as a
   list that is half written takes rights away.
3. `vw_keeper_ask --keeper <socket> --place helper --key <key>`, as root on the machine of
   the keeper, prints an invite for ten minutes. Put it into the file `invite` in the data
   directory of the new machine. The invite gives no right without the list.

A machine that once joined as Tier 4 stays that. It has to leave the network and join anew.
Without `--show-address yes` it tells no player its internet address, and what it sends
goes through a relay.

A spare keeper also needs the signature of the first one, as apps know only that. While the
first one lives, `vw_keeper_ask --place certificate --key <key of the spare>` prints it. Put
it into `keeper.certificate` in the data directory of the spare. It lasts 180 days, and the
log of the spare warns 60 days before the end.

Without its line a machine loses its right within a few seconds and can get it back. A
machine in `bans.txt` is put out for good: Nexus does not let that key in again.

The spare keeper changes nothing while the first one lives. Two keepers that act at once
would undo what the other one did.

## When the server is gone

A spare keeper takes over by hand, on a machine that new players can reach. Two things have
to be there before that day: a `keeper.certificate` on the spare, and an app that knows of
spare keepers. Older apps refuse a desk and a world server that a spare signed for.

1. Be sure that the first keeper is off and stays off. Stop `vw_machine` on the spare.
2. Put `identity.json`, `keeper.certificate` and `group.txt` of the spare into
   `/var/lib/vision-world-keeper` on the new machine (owner `vision-world-keeper`, mode 0600).
3. Put the last `bans.txt` there too, and add the fingerprint of the world server that is
   gone. Make `helpers.txt` with the machines that still run, and `spares.txt` with nobody:
   the line `# nobody`. The first keeper is an admin no more then.
4. Restore the database from the last copy, see [Database.md](Database.md).
5. `tools/deploy/install_server.sh <directory> --only-from everybody --founder <public key of
   the first keeper>`, and the options that the old server had.
6. Give the machine the old address or name, as apps ask the desk there. Players who are in
   the group already get in without the desk.

Without a `keeper.certificate` that still lasts, only the backup of the first keeper's
`identity.json` helps, as in "Moving". If that key was stolen and not only lost, make a
new version of the app.

## In-world AI script helper

To enable the server-side AI script helper (`https://api.nexus-projects.ai/v1/chat/completions`,
model `qwen4-35b-a3b`), place the bearer token in `/etc/vision-world/ai-token` owned by
`vision-world:vision-world` with mode `0600` (or point `VW_AI_TOKEN_FILE` to it). Optional
environment overrides `VW_AI_URL` and `VW_AI_MODEL` change the endpoint or model. The token is
never logged or sent to client apps; requests run off the 30 Hz world tick on a bounded worker
thread with an hourly per-player allowance.

## In the log

- The desk and the world server warn when the keeper signs nothing new. The desk has 23
  days left then, and the world server 5, after which apps refuse it. Look at
  `journalctl -u vision-world-keeper`.
- The keeper names every device that it removed from the place of a world server.
- The keeper says how many players are in the group whenever that changes, and the desk how many
  codes it gave and how many people it turned away, each minute in which somebody came.
- Codes, invites and secret keys are never logged.
