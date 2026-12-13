#!/usr/bin/env bash
# Replaces the running world server by a newer one, and goes back to the one before
# when the newer one lets no player in. Run it on the server, as root, after
# install_server.sh:
#
#   replace_world.sh [--new-protocol] <directory with the programs> <option for vw_bot_nexus>...
#
# The directory holds vw_server_nexus, vw_bot_nexus, and a file "protocol" with the
# protocol version of both. If the world needs newer tables, it also holds vw_database and
# the directory "migrations": the tables are brought up to date while the world stands
# still, and are as before if it has to go back. The same goes for the planet in the
# directory "planet". The options say where the bot asks to be let in: --desk and
# --desk-key, and those that begin with --nexus- where the world server has them too.
#
# Apps of another protocol cannot come in, so a change of protocol needs --new-protocol.
# Everybody in the world is thrown out for some seconds, and land that is in no database
# is lost. The keeper and the desk are not touched.
set -euo pipefail

readonly WORLD=vision-world
readonly PROGRAM=/usr/local/bin/vw_server_nexus
readonly PROTOCOL=/usr/local/share/vision-world/protocol
readonly TABLES=/usr/local/share/vision-world/migrations
readonly PLANET=/usr/local/share/vision-world/planet
readonly DATABASE=/etc/vision-world/database
# Holds the tables as they were, with all that people own: for root only, gone at the end.
readonly KEPT=/var/lib/vision-world-replace
readonly BOT=vision-world-bot
# One identity for good: the network remembers every device that ever joined.
readonly BOT_HOME="/var/lib/$BOT"
readonly BOT_PROGRAM=/usr/local/bin/vw_bot_nexus
readonly READY="Listening in the tunnel"
readonly SECONDS_TO_START=90
readonly VISITS=3
readonly SECONDS_OF_A_VISIT=90

usage() { sed -n '2,17s/^# \{0,1\}//p' "$0" >&2; exit 2; }
fail() { echo "$*" >&2; exit 1; }

is_new_protocol=no
[[ "${1:-}" != --new-protocol ]] || { is_new_protocol=yes; shift; }
[[ $# -ge 1 && -d "$1" ]] || usage
[[ "$(id -u)" == 0 ]] || fail "Run this as root."
directory="$1"
shift
for file in vw_server_nexus vw_bot_nexus protocol; do
  [[ -s "$directory/$file" ]] || fail "$directory has no $file."
done
[[ -x "$PROGRAM" ]] || fail "There is no world server yet. Run install_server.sh first."
exec 9> /run/lock/vision-world-replace
flock --nonblock 9 || fail "The world is being replaced already."

[[ ! -e "$KEPT/before.sql" ]] ||
  fail "Nothing was replaced: an update broke off, and $KEPT/before.sql holds the tables before."

running="$(cat "$PROTOCOL" 2>/dev/null || echo unknown)"
next="$(cat "$directory/protocol")"
if [[ "$running" != "$next" && "$is_new_protocol" == no ]]; then
  fail "Nothing was replaced: the world has protocol $running and this is $next." \
    "With --new-protocol only apps of $next can come in."
fi
is_same_planet() {
  [[ ! -d "$directory/planet" ]] || diff --recursive --brief "$directory/planet" "$PLANET" > /dev/null 2>&1
}
if cmp --silent "$directory/vw_server_nexus" "$PROGRAM" && is_same_planet && systemctl --quiet is-active "$WORLD"; then
  echo "The world is current."
  exit 0
fi

# A program that cannot even begin here costs nobody a second.
for program in vw_server_nexus vw_bot_nexus vw_database; do
  [[ -e "$directory/$program" ]] || continue
  needs="$(ldd "$directory/$program" 2>&1)" ||
    fail "Nothing was replaced: $program is no program for this machine. $needs"
  ! missing="$(grep "not found" <<< "$needs")" ||
    fail "Nothing was replaced: $program needs what this machine does not have. $missing"
done

as_world() { runuser -u "$WORLD" -- "$@"; }

# Says which version the tables have, and which one the new world works with.
tables() { as_world env VW_DATABASE_FILE="$DATABASE" "$KEPT/new/vw_database" "$@"; }

is_for_newer_tables=no
if [[ -f "$DATABASE" && -x "$directory/vw_database" && -d "$directory/migrations" ]]; then
  ! grep --quiet password "$DATABASE" ||
    fail "Nothing was replaced: update the tables by hand, as the database needs a password."
  rm -rf "$KEPT"
  install -d -m 0711 "$KEPT"
  install -d -m 0755 "$KEPT/new" "$KEPT/new/migrations"
  install -m 0755 "$directory/vw_database" "$KEPT/new/"
  install -m 0644 "$directory"/migrations/*.sql "$KEPT/new/migrations/"
  versions="$(tables version)" || fail "Nothing was replaced: the database does not answer."
  read -r has needs <<< "$(tr -cs '0-9' ' ' <<< "$versions")"
  [[ "$has" -le "$needs" ]] ||
    fail "Nothing was replaced: the tables have version $has, and this world needs $needs."
  [[ "$has" == "$needs" ]] || is_for_newer_tables=yes
fi

update_tables() {
  (umask 077 && as_world pg_dump --dbname="$(cat "$DATABASE")" > "$KEPT/before.part")
  mv "$KEPT/before.part" "$KEPT/before.sql"
  tables update "$KEPT/new/migrations"
}

# All or nothing. What the new tables added has to go too.
bring_tables_back() {
  { echo 'SET client_min_messages = warning; DROP SCHEMA public CASCADE; CREATE SCHEMA public;'
    echo 'ALTER SCHEMA public OWNER TO pg_database_owner; GRANT USAGE ON SCHEMA public TO PUBLIC;'
    echo "COMMENT ON SCHEMA public IS 'standard public schema';"
    cat "$KEPT/before.sql"
  } | as_world psql --no-psqlrc --quiet --single-transaction --set ON_ERROR_STOP=1 \
    --dbname="$(cat "$DATABASE")" > /dev/null
}

id "$BOT" >/dev/null 2>&1 || useradd --system --no-create-home --shell /usr/sbin/nologin "$BOT"
install -d -m 0700 -o "$BOT" -g "$BOT" "$BOT_HOME"

log_of_this_start() {
  local start
  start="$(systemctl show --property InvocationID --value "$WORLD")"
  [[ -z "$start" ]] || journalctl --output cat "_SYSTEMD_INVOCATION_ID=$start"
}

restarts() { systemctl show --property NRestarts --value "$WORLD"; }

# systemd starts a world that ended again and again.
has_ended() {
  ! systemctl --quiet is-active "$WORLD" || [[ "$(restarts)" != "$restarts_before" ]]
}

start_world() {
  systemctl reset-failed "$WORLD" 2>/dev/null || true
  systemctl restart "$WORLD" 9>&- || return 1
  restarts_before="$(restarts)"
  for _ in $(seq $((SECONDS_TO_START * 5))); do
    ! grep --quiet "$READY" <<< "$(log_of_this_start)" || return 0
    ! has_ended || { echo "The world ended by itself." >&2; return 1; }
    sleep 0.2
  done
  return 1
}

# The first visit can come before the network has told everyone where the world is.
a_player_comes_in() {
  for _ in $(seq "$VISITS"); do
    ! timeout "$SECONDS_OF_A_VISIT" setpriv --reuid "$BOT" --regid "$BOT" --clear-groups \
      --no-new-privs --inh-caps=-all -- "$BOT_PROGRAM" --data "$BOT_HOME" --count 1 \
      --seconds 5 "$@" || return 0
    ! has_ended || { echo "The world ended by itself." >&2; return 1; }
    sleep 2
  done
  return 1
}

bring_planet_back() {
  [[ -e "$PLANET.new-began" ]] || return 0
  rm -rf "$PLANET" "$PLANET.new-began"
  [[ ! -d "$PLANET.old" ]] || mv "$PLANET.old" "$PLANET"
}

go_back() {
  trap - EXIT
  bring_planet_back
  echo "Going back to the world before. The log of the new one ends with:" >&2
  log_of_this_start | tail -15 >&2
  mv "$PROGRAM" "$PROGRAM.failed"
  mv "$PROGRAM.old" "$PROGRAM"
  if [[ -f "$KEPT/before.sql" ]]; then
    systemctl stop "$WORLD" 9>&- || true
    bring_tables_back || fail "THE WORLD IS DOWN: its tables before are in $KEPT/before.sql"
    echo "The tables are as before." >&2
  fi
  start_world || fail "THE WORLD IS DOWN: the one before does not start either."
  rm -rf "$KEPT"
  fail "The world runs as before. The new one is kept as $PROGRAM.failed"
}

install -m 0755 "$directory/vw_bot_nexus" "$BOT_PROGRAM"
install -m 0755 "$directory/vw_server_nexus" "$PROGRAM.new"
cp --preserve=all "$PROGRAM" "$PROGRAM.old"
trap go_back EXIT
trap 'exit 130' INT TERM HUP
if ! is_same_planet; then
  rm -rf "$PLANET.old"
  touch "$PLANET.new-began"
  [[ ! -d "$PLANET" ]] || mv "$PLANET" "$PLANET.old"
  install -d -m 0755 "$PLANET"
  install -m 0644 "$directory"/planet/* "$PLANET/"
fi
mv "$PROGRAM.new" "$PROGRAM"
began="$(date +%s%3N)"
if [[ "$is_for_newer_tables" == yes ]]; then
  systemctl stop "$WORLD" 9>&-
  update_tables
fi
start_world
open_after="$(($(date +%s%3N) - began))"
a_player_comes_in "$@"
trap - EXIT
rm -rf "$PLANET.new-began" "$PLANET.old"
echo "$next" > "$PROTOCOL"
if [[ "$is_for_newer_tables" == yes ]]; then
  install -m 0755 "$KEPT/new/vw_database" /usr/local/bin/vw_database
  install -d -m 0755 "$TABLES"
  install -m 0644 "$KEPT"/new/migrations/*.sql "$TABLES/"
fi
rm -rf "$KEPT"
echo "The world was replaced: open again after $open_after ms, and a player came in."
