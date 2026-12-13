#!/usr/bin/env bash
# Tries watch_world.sh with stand-ins for systemctl and journalctl: a good day, then each alarm
# alone. Only for a container of its own, as root.
set -euo pipefail

[[ -f /.dockerenv && "$(id -u)" == 0 ]] || { sed -n '2,3s/^# \{0,1\}//p' "$0" >&2; exit 2; }
WATCH="$(dirname "$0")/watch_world.sh"
readonly WATCH
readonly DAY=/run/day
problems=0

mkdir -p "$DAY/programs"
export PATH="$DAY/programs:$PATH"
cat > "$DAY/programs/systemctl" <<'STUB'
#!/usr/bin/env bash
# show --value --property=<name> <unit>
cd /run/day
is_down() { grep -qsx "$1" down; }
case "${3#--property=}" in
  ActiveState) if is_down "$4"; then echo failed; else echo active; fi ;;
  MainPID) if is_down "$4"; then echo 0; else cat process; fi ;;
  CPUUsageNSec)
    used="$(cat "used.$4" 2>/dev/null || echo 0)"
    echo "$used"
    echo "$((used + $(cat "busy.$4" 2>/dev/null || echo 10000000)))" > "used.$4" ;;
esac
STUB
cat > "$DAY/programs/journalctl" <<'STUB'
#!/usr/bin/env bash
for option; do [[ "$option" != --unit=* ]] || cat "/run/day/log.${option#--unit=}"; done
STUB
chmod +x "$DAY"/programs/*

good_day() {
  rm -f "$DAY"/{used,busy,log}.* "$DAY/down"
  printf 'Codes given: %s\n' "3, turned away: 1" "2, turned away: 0" > "$DAY/log.vision-world-desk"
  printf 'Players in the group: %s\n' 9 12 > "$DAY/log.vision-world-keeper"
}
# expect <what> <status> <start of the line>
expect() {
  local said status=0
  said="$(bash "$WATCH" 1)" || status=$?
  if [[ "$status" == "$2" && "$said" == "$3"* && "$said" != *$'\n'* ]]; then
    echo "right: $1"
  else
    echo "WRONG: $1 ($status): $said"
    problems=1
  fi
  good_day
}

sleep infinity &
echo $! > "$DAY/process"
good_day
expect "a good day" 0 "Fine: 5 new codes and 1 people turned away"
echo "Codes given: 60, turned away: 400" >> "$DAY/log.vision-world-desk"
expect "many codes" 1 "LOOK: 65 new codes in the last hour. "
echo "Players in the group: 501" >> "$DAY/log.vision-world-keeper"
expect "many players" 1 "LOOK: 501 players in the group. "
echo 600000000 > "$DAY/busy.vision-world"
expect "a busy processor" 1 "LOOK: the world uses 60 % of a core. "
echo vision-world-keeper > "$DAY/down"
expect "one is down" 1 "LOOK: vision-world-keeper does not run. "
: > "$DAY/log.vision-world-desk"
expect "nobody came" 0 "Fine: 0 new codes"
(
  ulimit -n 20
  exec 10< /dev/null 11< /dev/null 12< /dev/null 13< /dev/null 14< /dev/null 15< /dev/null \
    16< /dev/null 17< /dev/null 18< /dev/null
  exec sleep infinity
) &
echo $! > "$DAY/process"
sleep 0.5
expect "many files" 1 "LOOK: vision-world-keeper has "
exit "$problems"
