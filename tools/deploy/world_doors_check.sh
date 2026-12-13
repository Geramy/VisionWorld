#!/usr/bin/env bash
# Tries world_doors.sh with a real firewall, and compares all rules after each step. Only for a
# container of its own with ufw, as root, with NET_ADMIN and without a network.
set -euo pipefail

[[ -f /.dockerenv && "$(id -u)" == 0 ]] || { sed -n '2,3s/^# \{0,1\}//p' "$0" >&2; exit 2; }
DOORS="$(dirname "$0")/world_doors.sh"
readonly DOORS
export VW_ONLY_FROM_FILE=/tmp/only-from
readonly HOME_ADDRESS=198.51.100.7 OLD_ADDRESS=203.0.113.9
problems=0

all_rules() { ufw show added | sed -n 's/^ufw //p' | sort; }
# expect <what> <rule>...
expect() {
  local what="$1"
  shift
  if diff <(printf '%s\n' "limit 22/tcp" "$@" | sort) <(all_rules); then
    echo "right: $what"
  else
    echo "WRONG: $what"
    problems=1
  fi
}
readonly OPEN=("limit 8443/tcp" "allow 51820/udp")
readonly CLOSED=("limit from $HOME_ADDRESS to any port 8443 proto tcp"
  "allow from $HOME_ADDRESS to any port 51820 proto udp")

ufw limit 22/tcp > /dev/null
ufw --force enable > /dev/null
"$DOORS" everybody > /dev/null
expect "open" "${OPEN[@]}"
"$DOORS" "$HOME_ADDRESS"
expect "closed" "${CLOSED[@]}"
[[ "$(cat "$VW_ONLY_FROM_FILE")" == "$HOME_ADDRESS" ]] || { echo "WRONG: not noted"; problems=1; }
"$DOORS" "$HOME_ADDRESS" > /dev/null
expect "closed twice" "${CLOSED[@]}"
ufw limit proto tcp from "$OLD_ADDRESS" to any port 8443 > /dev/null
ufw allow proto udp from "$OLD_ADDRESS" to any port 51820 comment 'by hand' > /dev/null
"$DOORS" "$HOME_ADDRESS" > /dev/null
expect "another address is gone" "${CLOSED[@]}"
for nonsense in "" home "1.2.3.4; reboot" 12 -- --help; do
  ! "$DOORS" "$nonsense" > /dev/null 2>&1 || { echo "WRONG: takes '$nonsense'"; problems=1; }
done
expect "nonsense changes nothing" "${CLOSED[@]}"
"$DOORS" everybody > /dev/null
expect "open again" "${OPEN[@]}"
exit "$problems"
