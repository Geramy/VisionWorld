#!/usr/bin/env bash
# Installs or updates the Vision World server on Ubuntu 24.04. Run it on the
# server, as root:
#
#   install_server.sh <vw_server_nexus> [option for the server]...
#
# The options are those of vw_server_nexus, such as --nexus-server. They are kept
# until this runs with others. The server finds the network by itself and remembers
# its key. After the first start the log shows that key; --nexus-key <key> then keeps
# the server to it even when its own memory is lost.
#
# It opens 8443/tcp (new players ask for a code) and 51820/udp (the tunnel) beside
# SSH. The same two must be open in the cloud firewall. The world itself listens
# only inside the tunnel.
#
# The first start also makes the group of all players in the existing Nexus network.
# That is a permanent record there, so run this only on the real server.
#
# THE IDENTITY in /var/lib/vision-world/identity.json owns the group of all
# players. Whoever has it is the owner; without it the group is lost. It is made
# on the first start and only the service can read it.
#   Back up:  stop the service, copy the file to a place that is offline and
#             encrypted, start the service. Never mail it or commit it.
#   Move:     stop and disable the service here, put the file in the same place on
#             the new server (owner vision-world, mode 0600), then run this there.
#             Never let two servers use it at once. Apps know the server's address
#             and key, so give the new one the old address or name.
set -euo pipefail

readonly USER_NAME=vision-world
readonly PROGRAM=/usr/local/bin/vw_server_nexus
readonly OPTIONS=/etc/vision-world/options
readonly UNIT=/etc/systemd/system/vision-world.service
readonly BUFFERS=/etc/sysctl.d/60-vision-world.conf
readonly DESK_PORT=8443
readonly TUNNEL_PORT=51820

usage() { sed -n '2,27s/^# \{0,1\}//p' "$0" >&2; exit 2; }
fail() { echo "$*" >&2; exit 1; }

[[ $# -ge 1 && -f "$1" ]] || usage
[[ "$(id -u)" == 0 ]] || fail "Run this as root."
# shellcheck source=/dev/null
. /etc/os-release
[[ "$ID $VERSION_ID" == "ubuntu 24.04" ]] || fail "This is for Ubuntu 24.04."
new_program="$1"
shift

export DEBIAN_FRONTEND=noninteractive
apt-get update -qq
apt-get install -y -qq ca-certificates libssl3t64 ufw

id "$USER_NAME" >/dev/null 2>&1 ||
  useradd --system --no-create-home --shell /usr/sbin/nologin "$USER_NAME"

install -d -m 0755 "$(dirname "$OPTIONS")"
if [[ $# -gt 0 || ! -f "$OPTIONS" ]]; then
  for option in "$@"; do
    [[ "$option" =~ ^[A-Za-z0-9._:/+=-]+$ ]] || fail "Cannot keep this option: $option"
  done
  echo "VISION_WORLD_OPTIONS=$*" > "$OPTIONS"
fi

cat > "$UNIT" <<UNIT
[Unit]
Description=Vision World server
Wants=network-online.target
After=network-online.target

[Service]
User=$USER_NAME
EnvironmentFile=$OPTIONS
ExecStart=$PROGRAM --data /var/lib/vision-world --desk-port $DESK_PORT --tunnel-port $TUNNEL_PORT \$VISION_WORLD_OPTIONS
Restart=always
RestartSec=5
LimitNOFILE=65536
StateDirectory=vision-world
StateDirectoryMode=0700
UMask=0077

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
RestrictAddressFamilies=AF_INET AF_INET6 AF_UNIX AF_NETLINK
RestrictNamespaces=yes
RestrictRealtime=yes
RestrictSUIDSGID=yes
SystemCallArchitectures=native
SystemCallFilter=@system-service

[Install]
WantedBy=multi-user.target
UNIT

# Ubuntu cuts what a socket may ask for to 208 KiB. The tunnel asks for 1 MiB, so that
# a burst from many players is not lost.
printf '%s\n' "net.core.rmem_max = 4194304" "net.core.wmem_max = 4194304" > "$BUFFERS"
sysctl --quiet --load="$BUFFERS"

ufw allow OpenSSH
# One address cannot open more than 6 connections in 30 s. An app needs one, once.
ufw limit "$DESK_PORT/tcp"
ufw allow "$TUNNEL_PORT/udp"
ufw --force enable

install -m 0755 "$new_program" "$PROGRAM"
systemctl daemon-reload
systemctl enable vision-world
started="$(date '+%Y-%m-%d %H:%M:%S')"
systemctl restart vision-world

for _ in $(seq 30); do
  log="$(journalctl --unit vision-world --since "$started" --output cat)"
  key="$(sed -n 's/^Public key: //p' <<< "$log" | tail -1)"
  [[ -z "$key" ]] || break
  sleep 1
done
[[ -n "${key:-}" ]] || fail "It did not start: journalctl -u vision-world"

echo
echo "Build the app with these two settings:"
echo "  desk: the address of this server, port $DESK_PORT"
echo "  key:  $key"
echo "Back up /var/lib/vision-world/identity.json now; see the top of this script."
echo "Is it in the network yet?  journalctl -u vision-world -f"
