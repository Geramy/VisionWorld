#!/usr/bin/env bash
# Keeps encrypted copies of the database on the server. Run it there, as root:
#
#   backup_database.sh --install <certificate>   a copy each hour from now on, and one at once
#   backup_database.sh                           one more copy, before an update of the tables
#
# Only who has the private key of the certificate can read a copy; never put that key on the
# server. docs/Database.md says how to make the two, how another machine fetches the copies
# and how to restore. It keeps those of 48 hours, and one a day for 14 days. Messages that
# wait to be read are in none.
#
#   backup_database.sh --let-fetch <public SSH key>
#
# gives the holder of that key the newest copy and nothing else.
set -euo pipefail

readonly NAME=vision-world-backup
readonly PROGRAM="/usr/local/bin/$NAME"
readonly CERTIFICATE=/etc/vision-world/backup-certificate.pem
readonly COPIES="/var/backups/vision-world"
readonly FETCHER=vision-world-copies

copy() {
  umask 027
  local file day
  file="$COPIES/hour-$(date -u +%Y%m%d-%H%M%S).cms"
  day="$COPIES/day-$(date -u +%Y%m%d).cms"
  pg_dump --format=custom --exclude-table-data=mail vision_world |
    openssl cms -encrypt -binary -stream -aes256 -outform DER -out "$file.part" "$CERTIFICATE"
  mv "$file.part" "$file"
  [[ -e "$day" ]] || ln "$file" "$day"
  find "$COPIES" -name 'hour-*' -mmin +$((48 * 60)) -delete
  find "$COPIES" -name 'day-*' -mmin +$((14 * 24 * 60)) -delete
  echo "Kept $(basename "$file"), $(stat -c %s "$file") bytes"
}

# The user has a home without write access, and its only key runs one command.
let_fetch() {
  local key home="/var/lib/$FETCHER"
  key="$(ssh-keygen -l -f "$1" > /dev/null && head -1 "$1")"
  id "$FETCHER" >/dev/null 2>&1 ||
    useradd --system --user-group --home-dir "$home" --shell /bin/sh "$FETCHER"
  install -d -m 0755 "$home" "$home/.ssh"
  echo "restrict,command=\"cat \\\"\$(ls $COPIES/hour-*.cms | tail -1)\\\"\" $key" \
    > "$home/.ssh/authorized_keys"
  chmod 0644 "$home/.ssh/authorized_keys"
  chgrp --recursive "$FETCHER" "$COPIES"
  chmod 2750 "$COPIES"
}

install_units() {
  openssl x509 -in "$1" -noout
  install -m 0644 "$1" "$CERTIFICATE"
  install -m 0755 "$0" "$PROGRAM"
  [[ -d "$COPIES" ]] || install -d -m 0750 -o postgres -g postgres "$COPIES"
  cat > "/etc/systemd/system/$NAME.service" <<UNIT
[Unit]
Description=Vision World: a copy of the database
After=postgresql.service

[Service]
Type=oneshot
User=postgres
ExecStart=$PROGRAM
NoNewPrivileges=yes
CapabilityBoundingSet=
ProtectSystem=strict
ReadWritePaths=$COPIES
ProtectHome=yes
PrivateTmp=yes
PrivateNetwork=yes
UNIT
  cat > "/etc/systemd/system/$NAME.timer" <<UNIT
[Unit]
Description=Vision World: a copy of the database each hour

[Timer]
OnCalendar=hourly
RandomizedDelaySec=5min
Persistent=yes

[Install]
WantedBy=timers.target
UNIT
  systemctl daemon-reload
  systemctl enable --now "$NAME.timer"
}

if [[ "${1:-}" == --install && -f "${2:-}" ]]; then
  install_units "$2"
elif [[ "${1:-}" == --let-fetch && -f "${2:-}" ]]; then
  let_fetch "$2"
  exit
elif [[ $# -gt 0 ]]; then
  sed -n '2,15s/^# \{0,1\}//p' "$0" >&2
  exit 2
elif [[ "$(id -un)" == postgres ]]; then
  copy
  exit
fi
systemctl start "$NAME"
journalctl --unit "$NAME" --lines 2 --output cat --no-pager
