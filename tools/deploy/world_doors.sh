#!/usr/bin/env bash
# Says who may reach the world, on its server, as root. SSH stays as it is.
#
#   world_doors.sh everybody     the whole internet may ask for a code and play
#   world_doors.sh <address>     only this address or network may
#   world_doors.sh --show        prints the rules
#
# Closing stops new players at once. Who is in the group already can probably still get in, as
# the world server sends to its members first and the firewall lets the answers pass. To stop
# everybody: systemctl stop vision-world.
set -euo pipefail

readonly ONLY_FROM="${VW_ONLY_FROM_FILE:-/etc/vision-world/only-from}"
readonly DESK_PORT=8443
readonly TUNNEL_PORT=51820

usage() { sed -n '2,10s/^# \{0,1\}//p' "$0" >&2; exit 2; }
# The rules of these two ports, as the words behind "ufw" without a comment.
rules() {
  ufw show added | sed -n "s/ comment '.*//; s/^ufw //p" |
    grep -E " ($DESK_PORT|$TUNNEL_PORT)(/| |\$)" || true
}
show() {
  local all
  all="$(rules)"
  echo "${all:-closed to everyone}"
}

[[ $# -eq 1 ]] || usage
[[ "$(id -u)" == 0 ]] || { echo "Run this as root." >&2; exit 1; }
if [[ "$1" == --show ]]; then show; exit; fi
[[ "$1" == everybody || "$1" =~ ^[0-9a-f.:/]*[0-9a-f]$ && "$1" == *[.:]* ]] || usage

# One address cannot open more than 6 connections in 30 s. An app needs one, once.
if [[ "$1" == everybody ]]; then
  desk="limit $DESK_PORT/tcp"
  tunnel="allow $TUNNEL_PORT/udp"
else
  desk="limit from $1 to any port $DESK_PORT proto tcp"
  tunnel="allow from $1 to any port $TUNNEL_PORT proto udp"
fi
before="$(rules)"
# The new ones first, so that whoever may stay is not cut off in between.
# shellcheck disable=SC2086
ufw $desk > /dev/null
# shellcheck disable=SC2086
ufw $tunnel > /dev/null
while read -r rule; do
  # shellcheck disable=SC2086
  [[ -z "$rule" || "$rule" == "$desk" || "$rule" == "$tunnel" ]] || ufw delete $rule > /dev/null
done <<< "$before"
echo "$1" > "$ONLY_FROM"
show
if [[ "$1" != everybody ]]; then
  echo "New players from elsewhere get no code any more. Those who are in the group already stay"
  echo "in, and can probably come back. To stop everybody: systemctl stop vision-world"
fi
