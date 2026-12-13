#!/usr/bin/env bash
# Tries replace_world.sh on good and broken worlds, in a stand-in Nexus network:
#
#   replace_world_check.sh <directory with vw_test_network, vw_keeper, vw_desk,
#                           vw_server_nexus and vw_bot_nexus>
#
# Only for a container of its own, as root and without a network: it installs programs
# and makes users, and puts a small systemctl and journalctl in the place of the real ones.
set -euo pipefail

[[ -f /.dockerenv && "$(id -u)" == 0 && -d "${1:-}" ]] || { sed -n '2,9s/^# \{0,1\}//p' "$0" >&2; exit 2; }
readonly PROGRAMS="$1"
readonly PROGRAM=/usr/local/bin/vw_server_nexus
SCRIPT="$(dirname "$0")/replace_world.sh"
readonly SCRIPT
readonly SERVICE=/run/service
problems=0

cat > /usr/local/sbin/systemctl <<'STUB'
#!/usr/bin/env bash
cd /run/service
running() { [[ -f pid ]] && kill -0 "$(cat pid)" 2>/dev/null; }
case "$*" in
  *is-active*) running ;;
  *InvocationID*) cat start ;;
  restart*)
    if running; then kill -TERM "$(cat pid)"; while running; do sleep 0.05; done; fi
    echo "$(($(cat start) + 1))" > start
    setsid runuser -u vision-world -- /usr/local/bin/vw_server_nexus $(cat options) \
      > "log.$(cat start)" 2>&1 < /dev/null &
    echo $! > pid ;;
esac
STUB
cat > /usr/local/sbin/journalctl <<'STUB'
#!/usr/bin/env bash
cat "/run/service/log.${!##*=}"
STUB
chmod +x /usr/local/sbin/*

for user in keeper desk vision-world; do
  useradd --system "$user"
  install -d -m 0700 -o "$user" "/data/$user"
done
install -d -m 0755 -o keeper /run/vw
mkdir -p /data/network "$SERVICE" /usr/local/share/vision-world
chmod a+rx /data/network
wait_for() { for _ in $(seq 300); do ! grep -q -- "$1" "$2" || return 0; sleep 0.1; done; cat "$2"; exit 1; }
"$PROGRAMS/vw_test_network" /data/network > /tmp/network 2>&1 &
wait_for --nexus-server /tmp/network
chmod a+r /data/network/*.crt
read -r -a network <<< "$(tr '\n' ' ' < /tmp/network)"
runuser -u keeper -- "$PROGRAMS/vw_keeper" --data /data/keeper --socket /run/vw/keeper.sock \
  --desk-user desk --world-user vision-world "${network[@]}" > /tmp/keeper 2>&1 &
wait_for Keeping /tmp/keeper
runuser -u desk -- "$PROGRAMS/vw_desk" --data /data/desk --keeper /run/vw/keeper.sock \
  --listen 127.0.0.1 --port 8443 > /tmp/desk 2>&1 &
wait_for Listening /tmp/desk
desk=(--desk 127.0.0.1:8443 --desk-key "$(sed -n 's/^Public key: //p' /tmp/keeper)")

echo 0 > "$SERVICE/start"
echo "--data /data/vision-world --keeper /run/vw/keeper.sock --tunnel-port 0 ${network[*]}" \
  > "$SERVICE/options"

# release <name> <protocol> <what its world server does>
release() {
  mkdir -p "/releases/$1"
  install "$PROGRAMS/vw_bot_nexus" "/releases/$1/"
  echo "$2" > "/releases/$1/protocol"
  printf '#!/bin/bash\n# %s\n%s\n' "$1" "$3" > "/releases/$1/vw_server_nexus"
}
readonly GOOD="exec $PROGRAMS/vw_server_nexus \"\$@\""
release first 1 "$GOOD"
release second 1 "$GOOD"
release other-protocol 2 "$GOOD"
release ends-at-once 1 "echo broken; exit 3"
release lets-nobody-in 1 "echo Listening in the tunnel; exec sleep 1000"

# expect <what> <exit code> <words it says> <release that runs afterwards> <argument>...
expect() {
  local what="$1" code="$2" words="$3" after="$4" result=0
  shift 4
  local began=$SECONDS
  "$SCRIPT" "$@" "${desk[@]}" "${network[@]}" > /tmp/out 2>&1 || result=$?
  echo "-- $what: $result after $((SECONDS - began)) s: $(tail -1 /tmp/out)"
  if [[ $result != "$code" ]] || ! grep -q -- "$words" /tmp/out || ! cmp -s "$PROGRAM" "/releases/$after/vw_server_nexus" ||
    ! systemctl is-active; then
    cat /tmp/out
    echo "FAIL: $what"
    problems=$((problems + 1))
  fi
}

install -m 0755 /releases/first/vw_server_nexus "$PROGRAM"
systemctl restart vision-world
expect "an unknown protocol" 1 "protocol unknown" first /releases/second
echo 1 > /usr/local/share/vision-world/protocol
expect "the same again" 0 "is current" first /releases/first
expect "a newer world" 0 "a player came in" second /releases/second
expect "another protocol" 1 "Nothing was replaced" second /releases/other-protocol
expect "a world that ends at once" 1 "runs as before" second /releases/ends-at-once
expect "a world that lets nobody in" 1 "runs as before" second /releases/lets-nobody-in
expect "another protocol that is wanted" 0 "a player came in" other-protocol --new-protocol /releases/other-protocol
[[ "$(cat /usr/local/share/vision-world/protocol)" == 2 ]] || { echo "FAIL: protocol"; problems=1; }
devices="$(find /var/lib/vision-world-bot -name identity.json | wc -l)"
[[ "$devices" == 1 ]] || { echo "FAIL: $devices identities of the bot"; problems=1; }
exit "$((problems > 0))"
