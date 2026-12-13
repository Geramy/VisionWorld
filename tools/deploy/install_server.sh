#!/usr/bin/env bash
# Installs or updates Vision World on Ubuntu 24.04. Run it on the server, as root:
#
#   install_server.sh <directory with the programs> [--prepare] [--only-from <address>]
#                     [option for the world server]...
#
# With --prepare it does everything except start the programs, also after a reboot.
# The first time it has to hear who may reach the two ports below: --only-from with an
# address, or with the word everybody. It keeps that until it hears something else.
#
# The directory is the one of build_server.sh. The options are those of
# vw_server_nexus, such as --max-players. Those that begin with --nexus- go to the
# keeper too, and --founder only to the keeper, see "When the server is gone" in
# docs/Server.md. They are kept until this runs with others. The server finds the network by
# itself and remembers its key. After the first start the log shows that key;
# --nexus-key <key> then keeps it to that network even when its own memory is lost.
#
# It opens 8443/tcp (new players ask for a code) and 51820/udp (the tunnel) beside
# SSH. The same two must be open in the cloud firewall. The world itself listens
# only inside the tunnel.
#
# The first start also makes the group of all players in the existing Nexus network.
# That is a permanent record there, so run this only on the real server.
#
# /var/lib/vision-world-keeper/identity.json owns that group and cannot be replaced.
# docs/Server.md says what to back up, what may be lost, and how to move.
#
# Land is kept in memory until /etc/vision-world/database holds the address of the
# database, see docs/Database.md. Then run this again. It never changes tables: a
# server whose tables are missing or too old does not start, and this says what to do.
set -euo pipefail

readonly PROGRAMS=(vw_keeper vw_keeper_ask vw_desk vw_server_nexus vw_database)
readonly SHARED=/usr/local/share/vision-world
readonly TABLES="$SHARED/migrations"
readonly KEEPER=vision-world-keeper
readonly DESK=vision-world-desk
readonly WORLD=vision-world
readonly SETTINGS=/etc/vision-world
readonly DATABASE="$SETTINGS/database"
readonly ONLY_FROM="$SETTINGS/only-from"
readonly KEEPER_SOCKET="/run/$KEEPER/keeper.sock"
readonly BUFFERS=/etc/sysctl.d/60-vision-world.conf
readonly DESK_PORT=8443
readonly TUNNEL_PORT=51820

usage() { sed -n '2,30s/^# \{0,1\}//p' "$0" >&2; exit 2; }
fail() { echo "$*" >&2; exit 1; }

[[ $# -ge 1 && -d "$1" ]] || usage
[[ "$(id -u)" == 0 ]] || fail "Run this as root."
# Nobody else may change what it writes, whatever the caller allows.
umask 022
# shellcheck source=/dev/null
. /etc/os-release
[[ "$ID $VERSION_ID" == "ubuntu 24.04" ]] || fail "This is for Ubuntu 24.04."
directory="$1"
shift
prepare=
if [[ "${1:-}" == --prepare ]]; then prepare=yes; shift; fi
only_from=
if [[ "${1:-}" == --only-from ]]; then
  only_from="${2:-}"
  [[ "$only_from" == everybody || "$only_from" =~ ^[0-9a-f.:/]+$ ]] || fail "Not an address."
  shift 2
fi
for program in "${PROGRAMS[@]}"; do
  [[ -f "$directory/$program" ]] || fail "$directory has no $program."
done
[[ -d "$directory/migrations" ]] || fail "$directory has no migrations."
[[ -s "$directory/protocol" ]] || fail "$directory has no protocol."

[[ -n "$only_from" || -f "$ONLY_FROM" ]] || fail "Say who may reach it, see --only-from."

export DEBIAN_FRONTEND=noninteractive
apt-get update -qq
apt-get install -y -qq ca-certificates libpq5 libssl3t64 ufw

for user in "$KEEPER" "$DESK" "$WORLD"; do
  id "$user" >/dev/null 2>&1 ||
    useradd --system --no-create-home --shell /usr/sbin/nologin "$user"
done

install -d -m 0755 "$SETTINGS"
[[ -z "$only_from" ]] || echo "$only_from" > "$ONLY_FROM"
only_from="$(cat "$ONLY_FROM")"
if [[ $# -gt 0 || ! -f "$SETTINGS/options" ]]; then
  network=()
  keeper=()
  world=()
  while [[ $# -gt 0 ]]; do
    [[ $# -ge 2 && "$1" == --* ]] || fail "An option needs a value: $1"
    for part in "$1" "$2"; do
      [[ "$part" =~ ^[A-Za-z0-9._:/+=-]+$ ]] || fail "Cannot keep this option: $part"
    done
    case "$1" in
      --nexus-*) network+=("$1" "$2") ;;
      --founder) keeper+=("$1" "$2") ;;
      *) world+=("$1" "$2") ;;
    esac
    shift 2
  done
  printf 'NETWORK_OPTIONS=%s\nKEEPER_OPTIONS=%s\nWORLD_OPTIONS=%s\n' \
    "${network[*]}" "${keeper[*]}" "${world[*]}" \
    > "$SETTINGS/options"
fi
if [[ -f "$DATABASE" ]]; then
  chown "$WORLD:" "$DATABASE"
  chmod 0600 "$DATABASE"
  echo "VW_DATABASE_FILE=$DATABASE" > "$SETTINGS/database-file"
  # PostgreSQL's own log must not repeat what people wrote or are called. Its DETAIL lines,
  # which terse leaves out, can quote a whole row.
  readonly QUIET="ALTER ROLE \"$WORLD\" SET log_error_verbosity = terse;
ALTER ROLE \"$WORLD\" SET log_parameter_max_length_on_error = 0;
ALTER ROLE \"$WORLD\" SET log_statement = none;"
  if id postgres >/dev/null 2>&1; then
    runuser -u postgres -- psql -X --quiet --set ON_ERROR_STOP=1 <<< "$QUIET" ||
      fail "Cannot tell the database to keep people's words out of its log."
  else
    printf 'The database is not on this machine. Run this there, for the user of the world:\n%s\n' \
      "$QUIET" >&2
  fi
fi

# write_unit <name, also of the user> <description> <families of addresses> <program and options>
#            <what it starts after> <more lines for [Service]> <memory> <tasks>
write_unit() {
  cat > "/etc/systemd/system/$1.service" <<UNIT
[Unit]
Description=$2
Wants=network-online.target
After=network-online.target $5

[Service]
User=$1
EnvironmentFile=$SETTINGS/options
ExecStart=/usr/local/bin/$4
Restart=always
RestartSec=5
LimitNOFILE=65536
LimitCORE=0
MemoryMax=$7
MemorySwapMax=0
TasksMax=$8
StateDirectory=$1
StateDirectoryMode=0700
UMask=0077
$6

NoNewPrivileges=yes
CapabilityBoundingSet=
ProtectSystem=strict
ProtectHome=yes
PrivateTmp=yes
PrivateDevices=yes
ProtectClock=yes
ProtectControlGroups=yes
ProtectHostname=yes
ProtectKernelLogs=yes
ProtectKernelModules=yes
ProtectKernelTunables=yes
ProtectProc=invisible
LockPersonality=yes
MemoryDenyWriteExecute=yes
RestrictAddressFamilies=$3
RestrictNamespaces=yes
RestrictRealtime=yes
RestrictSUIDSGID=yes
SystemCallArchitectures=native
SystemCallFilter=@system-service

[Install]
WantedBy=multi-user.target
UNIT
}

readonly ALL_FAMILIES="AF_INET AF_INET6 AF_UNIX AF_NETLINK"
write_unit "$KEEPER" "Vision World: keeper of the group of all players" "$ALL_FAMILIES" \
  "vw_keeper --data /var/lib/$KEEPER --socket $KEEPER_SOCKET --desk-user $DESK --world-user $WORLD \$NETWORK_OPTIONS \$KEEPER_OPTIONS" \
  "" "RuntimeDirectory=$KEEPER" 256M 64
write_unit "$DESK" "Vision World: codes for new players" "AF_INET AF_INET6 AF_UNIX" \
  "vw_desk --data /var/lib/$DESK --keeper $KEEPER_SOCKET --port $DESK_PORT" \
  "$KEEPER.service" "" 128M 32
write_unit "$WORLD" "Vision World: the world server" "$ALL_FAMILIES" \
  "vw_server_nexus --data /var/lib/$WORLD --keeper $KEEPER_SOCKET --tunnel-port $TUNNEL_PORT \$NETWORK_OPTIONS \$WORLD_OPTIONS" \
  "$KEEPER.service" "EnvironmentFile=-$SETTINGS/database-file" 2G 64

# Ubuntu cuts what a socket may ask for to 208 KiB. The tunnel asks for 1 MiB, so that
# a burst from many players is not lost.
printf '%s\n' "net.core.rmem_max = 4194304" "net.core.wmem_max = 4194304" > "$BUFFERS"
sysctl --quiet --load="$BUFFERS"

ufw status | grep -E '^(22/tcp|OpenSSH) ' >/dev/null || ufw allow OpenSSH
# One address cannot open more than 6 connections in 30 s. An app needs one, once.
if [[ "$only_from" == everybody ]]; then
  ufw limit "$DESK_PORT/tcp"
  ufw allow "$TUNNEL_PORT/udp"
else
  ufw limit proto tcp from "$only_from" to any port "$DESK_PORT"
  ufw allow proto udp from "$only_from" to any port "$TUNNEL_PORT"
  ufw delete limit "$DESK_PORT/tcp"
  ufw delete allow "$TUNNEL_PORT/udp"
fi
ufw --force enable

for program in "${PROGRAMS[@]}"; do
  install -m 0755 "$directory/$program" "/usr/local/bin/$program"
done
rm -rf "$TABLES"
install -d -m 0755 "$TABLES"
install -m 0644 "$directory"/migrations/* "$TABLES/"
install -m 0644 "$directory/protocol" "$SHARED/protocol"
systemctl daemon-reload
if [[ -n "$prepare" ]]; then
  echo "Everything is in place and nothing was started. Run this again without --prepare to start."
  exit 0
fi
started="$(date '+%Y-%m-%d %H:%M:%S')"
for service in "$KEEPER" "$DESK" "$WORLD"; do
  systemctl enable "$service"
  systemctl restart "$service"
done

for _ in $(seq 30); do
  log="$(journalctl --unit "$KEEPER" --since "$started" --output cat)"
  key="$(sed -n 's/^Public key: //p' <<< "$log" | tail -1)"
  [[ -z "$key" ]] || break
  sleep 1
done
[[ -n "${key:-}" ]] || fail "It did not start: journalctl -u $KEEPER"

echo
echo "Build the app with these two settings:"
echo "  desk: the address of this server, port $DESK_PORT"
echo "  key:  $key"
echo "Back up /var/lib/$KEEPER/identity.json now; see docs/Server.md."
if [[ -f "$DATABASE" ]]; then
  echo "If the world server asks for newer tables: stop it, back up the database, and run"
  echo "  sudo -u $WORLD VW_DATABASE_FILE=$DATABASE vw_database update $TABLES"
else
  echo "There is no $DATABASE, so land is lost when the world server stops."
fi
echo "Are they in the network yet?  journalctl -f -u '$WORLD*'"
