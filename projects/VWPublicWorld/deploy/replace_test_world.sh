#!/usr/bin/env bash
# Starts or replaces the public test world on Ubuntu 24.04. Run it on the server, as root:
#
#   replace_test_world.sh <directory with the programs> <public address of this server>
#   replace_test_world.sh --back <port>    brings back the programs before the last ones
#
# The directory holds vw_public_test_server, vw_public_test_bot, and a file "protocol" with
# the protocol version of both. The world listens on port 7800 + protocol, for TCP and UDP,
# so apps of the version before still find theirs: the worlds of the last two stay.
#
# A bot has to come in, or the programs before run again. Whoever is in the world is thrown
# out for some seconds, and everything in it is forgotten. The world is not encrypted and
# open to anyone. ufw lets people in to the ports of these worlds only, and only once
# /opt/vision-world-test/open exists.
set -euo pipefail

readonly WORLD=vision-world-test
readonly BOTS=vision-world-test-bots
readonly ROOT=/opt/vision-world-test
readonly PROGRAMS=(vw_public_test_server vw_public_test_bot)
readonly PEOPLE=Grace,Alan,Katherine,Edsger,Barbara,Ann,Margaret,Dennis,Radia,Tim
readonly BOT_COUNT=16
readonly SECONDS_TO_START=40

usage() { sed -n '2,16s/^# \{0,1\}//p' "$0" >&2; exit 2; }
fail() { echo "$*" >&2; exit 1; }

# write_unit <name, with an instance for each port> <description> <program and options>
#            <more lines for [Service]>
write_unit() {
  cat > "/etc/systemd/system/$1@.service" <<UNIT
[Unit]
Description=$2
Wants=network-online.target
After=network-online.target

[Service]
User=$WORLD
ExecStart=$ROOT/%i/$3
Restart=on-failure
RestartSec=3
TimeoutStopSec=10
LimitNOFILE=4096
LimitCORE=0
MemoryAccounting=yes
MemorySwapMax=0
UMask=0077
$4

NoNewPrivileges=yes
CapabilityBoundingSet=
ProtectSystem=strict
ProtectHome=yes
PrivateTmp=yes
PrivateDevices=yes
PrivateUsers=yes
PrivateIPC=yes
RemoveIPC=yes
ProtectClock=yes
ProtectControlGroups=yes
ProtectHostname=yes
ProtectKernelLogs=yes
ProtectKernelModules=yes
ProtectKernelTunables=yes
ProtectProc=invisible
ProcSubset=pid
LockPersonality=yes
MemoryDenyWriteExecute=yes
RestrictAddressFamilies=AF_INET AF_INET6
RestrictNamespaces=yes
RestrictRealtime=yes
RestrictSUIDSGID=yes
SystemCallArchitectures=native
SystemCallFilter=@system-service
SystemCallFilter=~@privileged @resources
SystemCallErrorNumber=EPERM

[Install]
WantedBy=multi-user.target
UNIT
}

log_of_this_start() {
  local start
  start="$(systemctl show --property InvocationID --value "$WORLD@$port")"
  [[ -z "$start" ]] || journalctl --output cat "_SYSTEMD_INVOCATION_ID=$start"
}

start_world() {
  systemctl stop "$BOTS@$port" 2>/dev/null || true
  systemctl reset-failed "$WORLD@$port" "$BOTS@$port" 2>/dev/null || true
  systemctl restart "$WORLD@$port" || return 1
  for _ in $(seq $((SECONDS_TO_START * 5))); do
    ! grep --quiet "^Listening on " <<< "$(log_of_this_start)" || return 0
    [[ "$(systemctl show --property NRestarts --value "$WORLD@$port")" == 0 ]] || return 1
    sleep 0.2
  done
  return 1
}

a_player_comes_in() {
  local address
  address="$(cat "$ROOT/address")"
  timeout 30 setpriv --reuid "$WORLD" --regid "$WORLD" --clear-groups --no-new-privs \
    --inh-caps=-all -- "$ROOT/$port/vw_public_test_bot" --host "$address" --port "$port" \
    --people Newcomer --behaviour stand --seconds 3 --min-updates 50
}

# firewall <port> [delete]
firewall() {
  [[ -f "$ROOT/open" ]] || return 0
  local protocol
  for protocol in tcp udp; do
    ufw ${2:+"$2"} allow proto "$protocol" to "$(cat "$ROOT/address")" port "$1" > /dev/null < /dev/null
  done
}

# The programs of now and those before change places.
go_back() {
  trap - EXIT
  log_of_this_start | tail -15 >&2
  [[ -d "$ROOT/$port.old" ]] || { systemctl disable --now "$WORLD@$port" 2>/dev/null || true
    fail "The world on port $port does not run, and there is none before it."; }
  rm -rf "$ROOT/$port.failed"
  mv "$ROOT/$port" "$ROOT/$port.failed"
  mv "$ROOT/$port.old" "$ROOT/$port"
  start_world || fail "THE WORLD IS DOWN: the one before does not start either."
  systemctl start "$BOTS@$port"
  echo "The world before runs again on port $port."
}

[[ $# == 2 ]] || usage
[[ "$(id -u)" == 0 ]] || fail "Run this as root."
exec 9> /run/lock/vision-world-test
flock --wait 120 9 || fail "The world is being replaced already."

if [[ "$1" == --back ]]; then
  port="$2"
  [[ "$port" =~ ^78[0-9][0-9]$ && -d "$ROOT/$port.old" ]] || fail "There is no world before."
  go_back
  exit 0
fi

directory="$1"
for file in "${PROGRAMS[@]}" protocol; do
  [[ -s "$directory/$file" ]] || fail "$directory has no $file."
done
protocol="$(cat "$directory/protocol")"
[[ "$protocol" =~ ^[0-9]{1,2}$ ]] || fail "This is no protocol version: $protocol"
[[ "$2" =~ ^[0-9.]+$ ]] || fail "This is no IPv4 address: $2"
port=$((7800 + 10#$protocol))

id "$WORLD" >/dev/null 2>&1 ||
  useradd --system --no-create-home --shell /usr/sbin/nologin "$WORLD"
install -d -m 0755 "$ROOT"
echo "$2" > "$ROOT/address"
before="$(cat "/etc/systemd/system/$WORLD@.service" "/etc/systemd/system/$BOTS@.service" 2>/dev/null || true)"
write_unit "$WORLD" "Vision World: public test world on port %i, unencrypted" \
  "vw_public_test_server --listen $2 --port %i --unencrypted-test yes --max-players 64 --connections-per-device 8" \
  $'MemoryMax=1G\nTasksMax=64\nCPUWeight=1000'
# They can talk to this machine only.
write_unit "$BOTS" "Vision World: the bots in the test world on port %i" \
  "vw_public_test_bot --host $2 --port %i --count $BOT_COUNT --people $PEOPLE --agree-after 2 --answer-after 2 --behaviour wander --seconds 0" \
  "$(printf 'MemoryMax=512M\nTasksMax=64\nCPUWeight=100\nNice=10\nIPAddressDeny=any\nIPAddressAllow=%s' "$2")"
systemctl daemon-reload
after="$(cat "/etc/systemd/system/$WORLD@.service" "/etc/systemd/system/$BOTS@.service")"

is_current=yes
[[ "$before" == "$after" ]] || is_current=no
for program in "${PROGRAMS[@]}"; do
  cmp --silent "$directory/$program" "$ROOT/$port/$program" || is_current=no
done
if [[ $is_current == yes ]] && systemctl --quiet is-active "$WORLD@$port" &&
  systemctl --quiet is-active "$BOTS@$port"; then
  echo "The test world on port $port is current."
  exit 0
fi

rm -rf "$ROOT/$port.new"
install -d -m 0755 "$ROOT/$port.new"
for program in "${PROGRAMS[@]}"; do
  install -m 0755 "$directory/$program" "$ROOT/$port.new/"
done
trap 'go_back; exit 1' EXIT
trap 'exit 130' INT TERM HUP
if [[ -d "$ROOT/$port" ]]; then
  rm -rf "$ROOT/$port.old"
  mv "$ROOT/$port" "$ROOT/$port.old"
fi
mv "$ROOT/$port.new" "$ROOT/$port"
began="$(date +%s%3N)"
start_world
open_after="$(($(date +%s%3N) - began))"
a_player_comes_in
trap - EXIT
systemctl enable --quiet "$WORLD@$port" "$BOTS@$port"
systemctl start "$BOTS@$port"
firewall "$port"

# The last two protocols stay.
find "$ROOT" -maxdepth 1 -regex '.*/78[0-9][0-9]' -printf '%f\n' | sort -n | head -n -2 |
  while read -r old; do
    firewall "$old" delete
    systemctl disable --now "$BOTS@$old" "$WORLD@$old" 2>/dev/null || true
    systemctl reset-failed "$BOTS@$old" "$WORLD@$old" 2>/dev/null || true
    rm -rf "${ROOT:?}/$old" "${ROOT:?}/$old.old" "${ROOT:?}/$old.failed"
  done
echo "The test world runs on port $port, open again after $open_after ms, and a player came in."
