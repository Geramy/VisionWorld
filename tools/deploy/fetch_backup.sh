#!/usr/bin/env bash
# Fetches the newest copy of the database onto a second machine. Run it there each hour, for
# example from crontab, as a user without special rights:
#
#   fetch_backup.sh <user and server> <private SSH key> <known hosts file> <directory>
#
# The server has to know the key, see backup_database.sh --let-fetch. It keeps the copies of
# 48 hours, and one a day for 14 days. When none came for 3 hours there is a file NO-NEW-COPY
# in the directory, and each call ends with an error.
set -euo pipefail
umask 077

[[ $# -eq 4 ]] || { sed -n '2,10s/^# \{0,1\}//p' "$0" >&2; exit 2; }
mkdir -p "$4"
cd "$4"
exec 9> lock
flock --nonblock 9 || exit 0

fetch() {
  ssh -o BatchMode=yes -o ConnectTimeout=20 -o IdentitiesOnly=yes -o ServerAliveInterval=20 \
    -o StrictHostKeyChecking=yes -o UserKnownHostsFile="$3" -i "$2" "$1" > part &&
    openssl cms -cmsout -inform DER -in part -noout &&
    ! cmp --silent part newest
}

now="$(date -u +%Y%m%d-%H%M%S)"
if fetch "$@"; then
  mv part "hour-$now.cms"
  ln -f "hour-$now.cms" newest
  [[ -e "day-${now%-*}.cms" ]] || ln "hour-$now.cms" "day-${now%-*}.cms"
fi
rm -f part
# One copy always stays, under the name newest, also when no new one comes any more.
find . -name 'hour-*' -mmin +$((48 * 60)) -delete
find . -name 'day-*' -mmin +$((14 * 24 * 60)) -delete

if [[ -z "$(find . -name newest -mmin -180)" ]]; then
  echo "No new copy for 3 hours, at $now" | tee NO-NEW-COPY >&2
  exit 1
fi
rm -f NO-NEW-COPY
