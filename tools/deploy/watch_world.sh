#!/usr/bin/env bash
# Says in one line how the world server is doing, for noticing abuse. Run it there as root.
# It names nobody: no names, no addresses, no keys.
#
#   watch_world.sh [seconds]   how long it measures the processor, 300 if nothing is said
#
# The line begins with "LOOK:", and it ends with 1, when there is something to look at.
set -euo pipefail

[[ $# -le 1 && "${1:-300}" =~ ^[1-9][0-9]{0,3}$ ]] ||
  { sed -n '2,7s/^# \{0,1\}//p' "$0" >&2; exit 2; }
readonly TIME="${1:-300}"
readonly MOST_CODES=60 MOST_PLAYERS=500 MOST_PROCESSOR=50
readonly KEEPER=vision-world-keeper DESK=vision-world-desk WORLD=vision-world

of() { systemctl show --value --property="$2" "$1"; }
# log <unit> [since]
log() { journalctl --quiet --no-pager --output=cat --unit="$1" ${2:+--since="$2"} 2>/dev/null || true; }
sum() { sed -n "s/.*$1\([0-9][0-9]*\).*/\1/p" | awk '{ sum += $1 } END { print sum + 0 }'; }
alarms=()

keeper_before="$(of "$KEEPER" CPUUsageNSec)"
world_before="$(of "$WORLD" CPUUsageNSec)"
sleep "$TIME"
# processor <unit> <nanoseconds before>
processor() { echo $((($(of "$1" CPUUsageNSec) - $2) / (TIME * 10000000))); }

for unit in "$KEEPER" "$DESK" "$WORLD"; do
  [[ "$(of "$unit" ActiveState)" == active ]] || alarms+=("$unit does not run")
done
keeper="$(processor "$KEEPER" "$keeper_before" 2>/dev/null || echo 0)"
world="$(processor "$WORLD" "$world_before" 2>/dev/null || echo 0)"
((keeper <= MOST_PROCESSOR)) || alarms+=("the keeper uses $keeper % of a core")
((world <= MOST_PROCESSOR)) || alarms+=("the world uses $world % of a core")

desk_log="$(log "$DESK" -60min)"
codes="$(sum 'Codes given: ' <<< "$desk_log")"
turned_away="$(sum 'turned away: ' <<< "$desk_log")"
((codes <= MOST_CODES)) || alarms+=("$codes new codes in the last hour")

players="$(log "$KEEPER" | sed -n 's/^Players in the group: //p' | tail -1)"
((${players:-0} <= MOST_PLAYERS)) || alarms+=("$players players in the group")

most_files=0
for unit in "$KEEPER" "$DESK" "$WORLD"; do
  process="$(of "$unit" MainPID)"
  [[ "$process" != 0 ]] || continue
  files="$(find "/proc/$process/fd" -mindepth 1 2>/dev/null | wc -l)"
  limit="$(awk '/^Max open files/ { print $4 }' "/proc/$process/limits")"
  ((files > most_files)) && most_files="$files"
  ((files <= limit / 2)) || alarms+=("$unit has $files of $limit files open")
done

numbers="$codes new codes and $turned_away people turned away in the last hour, \
${players:-unknown number of} players in the group, keeper $keeper % and world $world % of a core, \
at most $most_files files open"
if ((${#alarms[@]})); then
  printf -v all '%s; ' "${alarms[@]}"
  echo "LOOK: ${all%; }. All numbers: $numbers."
  exit 1
fi
echo "Fine: $numbers."
