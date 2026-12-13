#!/usr/bin/env bash
# Replaces the running world server by a newer one, and goes back to the one before
# when the newer one lets no player in. Run it on the server, as root, after
# install_server.sh:
#
#   replace_world.sh [--new-protocol] <directory with the programs> <option for vw_bot_nexus>...
#
# The directory holds vw_server_nexus, vw_bot_nexus, and a file "protocol" with the
# protocol version of both. The options say where the bot asks to be let in: --desk and
# --desk-key, and those that begin with --nexus- where the world server has them too.
#
# Apps of another protocol cannot come in, so a change of protocol needs --new-protocol.
# Everybody in the world is thrown out for some seconds, and land that is in no database
# is lost. The keeper and the desk are not touched.
set -euo pipefail

readonly WORLD=vision-world
readonly PROGRAM=/usr/local/bin/vw_server_nexus
readonly PROTOCOL=/usr/local/share/vision-world/protocol
readonly BOT=vision-world-bot
# One identity for good: the network remembers every device that ever joined.
readonly BOT_HOME="/var/lib/$BOT"
readonly BOT_PROGRAM=/usr/local/bin/vw_bot_nexus
readonly READY="Listening in the tunnel"
readonly SECONDS_TO_START=90
readonly VISITS=3
readonly SECONDS_OF_A_VISIT=90

usage() { sed -n '2,16s/^# \{0,1\}//p' "$0" >&2; exit 2; }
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

running="$(cat "$PROTOCOL" 2>/dev/null || echo unknown)"
next="$(cat "$directory/protocol")"
if [[ "$running" != "$next" && "$is_new_protocol" == no ]]; then
  fail "Nothing was replaced: the world has protocol $running and this is $next." \
    "With --new-protocol only apps of $next can come in."
fi
if cmp --silent "$directory/vw_server_nexus" "$PROGRAM" && systemctl --quiet is-active "$WORLD"; then
  echo "The world is current."
  exit 0
fi

# A program that cannot even begin here costs nobody a second.
for program in vw_server_nexus vw_bot_nexus; do
  needs="$(ldd "$directory/$program" 2>&1)" ||
    fail "Nothing was replaced: $program is no program for this machine. $needs"
  ! missing="$(grep "not found" <<< "$needs")" ||
    fail "Nothing was replaced: $program needs what this machine does not have. $missing"
done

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

go_back() {
  trap - EXIT
  echo "Going back to the world before. The log of the new one ends with:" >&2
  log_of_this_start | tail -15 >&2
  mv "$PROGRAM" "$PROGRAM.failed"
  mv "$PROGRAM.old" "$PROGRAM"
  start_world || fail "THE WORLD IS DOWN: the one before does not start either."
  fail "The world runs as before. The new one is kept as $PROGRAM.failed"
}

install -m 0755 "$directory/vw_bot_nexus" "$BOT_PROGRAM"
install -m 0755 "$directory/vw_server_nexus" "$PROGRAM.new"
cp --preserve=all "$PROGRAM" "$PROGRAM.old"
trap go_back EXIT
trap 'exit 130' INT TERM HUP
mv "$PROGRAM.new" "$PROGRAM"
began="$(date +%s%3N)"
start_world
open_after="$(($(date +%s%3N) - began))"
a_player_comes_in "$@"
trap - EXIT
echo "$next" > "$PROTOCOL"
echo "The world was replaced: open again after $open_after ms, and a player came in."
