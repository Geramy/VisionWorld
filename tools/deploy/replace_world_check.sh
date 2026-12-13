#!/usr/bin/env bash
# Tries replace_world.sh on good and broken worlds, in a stand-in Nexus network:
#
#   replace_world_check.sh <directory with vw_test_network, vw_keeper, vw_desk,
#                           vw_server_nexus, vw_bot_nexus, vw_database and migrations>
#
# Only for a container of its own with PostgreSQL, as root and without a network: it installs programs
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
  *NRestarts*) echo 0 ;;
  stop* | restart*)
    if running; then kill -TERM "$(cat pid)"; while running; do sleep 0.05; done; fi
    [[ "$1" == restart ]] || exit 0
    echo "$(($(cat start) + 1))" > start
    setsid runuser -u vision-world -- env $(cat environment 2>/dev/null) /usr/local/bin/vw_server_nexus $(cat options) \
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
wait_for() { for _ in $(seq 300); do ! grep -qs -- "$1" "$2" || return 0; sleep 0.1; done; cat "$2"; exit 1; }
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

# release <name> <protocol>, with a good world server that no other release has
release() {
  mkdir -p "/releases/$1"
  install "$PROGRAMS/vw_bot_nexus" "$PROGRAMS/vw_server_nexus" "/releases/$1/"
  echo "$2" > "/releases/$1/protocol"
  cp -r "$PROGRAMS/planet" "/releases/$1/"
  echo "$1" >> "/releases/$1/vw_server_nexus"
}
# broken <name> <what its world server says> <seconds until it ends> <option for cc>...
broken() {
  release "$1" 1
  printf '#include <stdio.h>\n#include <unistd.h>\nint main(void) { puts("%s"); fflush(stdout); sleep(%d); return 3; }\n' \
    "$2" "$3" | cc -x c - -o "/releases/$1/vw_server_nexus" "${@:4}"
}
release first 1
release second 1
release other-protocol 2
broken ends-at-once "broken" 0
broken ends-later "broken" 5
broken ends-when-open "Listening in the tunnel" 1
broken lets-nobody-in "Listening in the tunnel" 1000
cc -shared -x c /dev/null -o /tmp/libgone.so
broken lacks-a-library "broken" 0 -Wl,--no-as-needed -L/tmp -lgone
rm /tmp/libgone.so
release other-processor 1
# The two bytes at 18 name the processor: 183 is ARM, 62 is AMD and Intel.
[[ "$(uname -m)" == x86_64 ]] && processor='\xb7' || processor='\x3e'
printf '%b' "$processor" | dd of=/releases/other-processor/vw_server_nexus bs=1 seek=18 conv=notrunc status=none

# expect <what> <exit code> <words it says> <seconds it may take> <release that runs afterwards>
#        <argument>...
expect() {
  local what="$1" code="$2" words="$3" limit="$4" after="$5" result=0
  shift 5
  local began=$SECONDS started
  started="$(cat "$SERVICE/start")"
  "$SCRIPT" "$@" "${desk[@]}" "${network[@]}" > /tmp/out 2>&1 || result=$?
  local took=$((SECONDS - began))
  echo "-- $what: $result after $took s: $(tail -1 /tmp/out)"
  if [[ "$words" == Nothing* && "$(cat "$SERVICE/start")" != "$started" ]]; then
    echo "FAIL: $what: the world was started again"
    problems=$((problems + 1))
  fi
  if [[ $result != "$code" || $took -gt $limit ]] || ! grep -q -- "$words" /tmp/out || ! cmp -s "$PROGRAM" "/releases/$after/vw_server_nexus" ||
    ! systemctl is-active; then
    cat /tmp/out
    echo "FAIL: $what"
    problems=$((problems + 1))
  fi
}

install -m 0755 /releases/first/vw_server_nexus "$PROGRAM"
cp -r /releases/first/planet /usr/local/share/vision-world/
systemctl restart vision-world
expect "an unknown protocol" 1 "Nothing was replaced" 2 first /releases/second
echo 1 > /usr/local/share/vision-world/protocol
expect "the same again" 0 "is current" 2 first /releases/first
expect "a newer world" 0 "a player came in" 60 second /releases/second
expect "another protocol" 1 "Nothing was replaced" 2 second /releases/other-protocol
expect "a world without a library" 1 "Nothing was replaced.*libgone" 2 second /releases/lacks-a-library
expect "a world for another processor" 1 "Nothing was replaced" 2 second /releases/other-processor
expect "a world that ends at once" 1 "ended by itself" 10 second /releases/ends-at-once
expect "a world that ends later" 1 "ended by itself" 15 second /releases/ends-later
expect "a world that ends when it is open" 1 "ended by itself" 60 second /releases/ends-when-open
expect "a world that lets nobody in" 1 "runs as before" 60 second /releases/lets-nobody-in
expect "another protocol that is wanted" 0 "a player came in" 60 other-protocol --new-protocol /releases/other-protocol
[[ "$(cat /usr/local/share/vision-world/protocol)" == 2 ]] || { echo "FAIL: protocol"; problems=1; }

# The newest tables are missing, and a person is in the older ones.
readonly DATABASE=/etc/vision-world/database
postgres="$(find /usr/lib/postgresql -name initdb -printf "%h" -quit)"
install -d -o postgres /run/postgresql /data/postgres
runuser -u postgres -- "$postgres/initdb" --pgdata /data/postgres --auth peer > /tmp/postgres
runuser -u postgres -- "$postgres/pg_ctl" --pgdata /data/postgres --wait --log /tmp/postgres.log \
  --options "-c listen_addresses= -k /run/postgresql" start > /tmp/postgres
runuser -u postgres -- createuser vision-world
runuser -u postgres -- createdb --owner vision-world vision_world
install -d /etc/vision-world
echo "host=/run/postgresql dbname=vision_world" > "$DATABASE"
chown vision-world "$DATABASE"
chmod 0600 "$DATABASE"
cp -r "$PROGRAMS/migrations" /tmp/migrations
rm "$(find /tmp/migrations -name "*.sql" | sort | tail -1)"
as_world() { runuser -u vision-world -- env "VW_DATABASE_FILE=$DATABASE" "$@"; }
as_world "$PROGRAMS/vw_database" update /tmp/migrations > /dev/null
as_world psql --quiet --command "INSERT INTO people VALUES (7, false)" vision_world
# Each copy has another \restrict.
content() { as_world pg_dump vision_world | grep -v restrict; }
content > /tmp/older
with_tables() {
  install "$PROGRAMS/vw_database" "/releases/$1/"
  cp -r "$PROGRAMS/migrations" "/releases/$1/"
}
broken tables-lets-nobody-in "Listening in the tunnel" 1000
release broken-tables 2
release newer-tables 2
for name in tables-lets-nobody-in broken-tables newer-tables; do with_tables "$name"; done
echo "CREATE TABLE half_done (); SELECT 1 / 0;" > /releases/broken-tables/migrations/9999_broken.sql
(cd /releases/broken-tables/migrations && mv 9999_broken.sql \
  "$(printf '%04d_broken.sql' "$(($(find . -name '*.sql' | wc -l)))")")

tables_are() {
  content > /tmp/content
  if [[ "$1" == older ]]; then cmp /tmp/older /tmp/content && return; else
    [[ "$(as_world psql -XAtc 'SELECT person FROM people' vision_world)" == 7 ]] &&
      ! cmp -s /tmp/older /tmp/content && return
  fi
  echo "FAIL: the tables are not the $1 ones"
  problems=$((problems + 1))
}
expect "newer tables, but nobody gets in" 1 "runs as before" 60 other-protocol --new-protocol /releases/tables-lets-nobody-in
tables_are older
expect "tables that cannot be updated" 1 "runs as before" 60 other-protocol /releases/broken-tables
tables_are older
echo "VW_DATABASE_FILE=$DATABASE" > "$SERVICE/environment"
expect "newer tables" 0 "a player came in" 60 newer-tables /releases/newer-tables
tables_are newer
[[ ! -e /var/lib/vision-world-replace ]] || { echo "FAIL: the old tables were kept"; problems=1; }

devices="$(find /var/lib/vision-world-bot -name identity.json | wc -l)"
[[ "$devices" == 1 ]] || { echo "FAIL: $devices identities of the bot"; problems=1; }
exit "$((problems > 0))"
