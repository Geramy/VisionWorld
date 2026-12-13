#!/usr/bin/env bash
# Brings this commit to TestFlight on every system, after the live world has moved to it.
#
#   testflight_all.sh archive [system]...   archives and checks, sends nothing
#   testflight_all.sh send [system]...      sends what is archived, and gives it to the groups
#   testflight_all.sh all [system]...       both, one after the other
#
# Without a system it takes ios, visionos and macos, in this order. A system that fails does not
# hold the others back, but the program then ends with an error. The internal groups get every
# build by themselves.
#
#   VW_GROUPS        other groups that get it after Apple's beta review, with commas between them
#   VW_LIVE_PROTOCOLS what the live world accepts, see testflight.sh
#   VW_TRIAL         a command that has to succeed for each system before it is sent. It gets the
#                    system and the folder of its archive
# See testflight.sh for all the others.
set -uo pipefail

here="$(cd "$(dirname "$0")" && pwd)"
root="$(cd "$here/../.." && pwd)"
step="${1:-}"
[[ "$step" == archive || "$step" == send || "$step" == all ]] ||
  { sed -n '2,17s/^# \{0,1\}//p' "$0" >&2; exit 2; }
shift
[[ $# -gt 0 ]] || set -- ios visionos macos
export VW_WORLD_DOOR=nexus
IFS=, read -r -a groups <<< "${VW_GROUPS:-}"
failed=()
sent=()

say() { echo "$(date +%H:%M:%S) $*"; }
number_of() {
  plutil -extract ApplicationProperties.CFBundleVersion raw \
    "$root/build/testflight/$1/VisionWorld.xcarchive/Info.plist"
}

archive() { "$here/testflight.sh" "$1" archive check; }

send() {
  if [[ -n "${VW_TRIAL:-}" ]]; then
    "$VW_TRIAL" "$1" "$root/build/testflight/$1/VisionWorld.xcarchive" || return 1
  fi
  "$here/testflight.sh" "$1" number send
}

give() {
  "$here/testflight_builds.py" encryption "$1" "$(number_of "$1")" &&
    "$here/testflight_builds.py" give "$1" "$(number_of "$1")" ${groups[@]+"${groups[@]}"}
}

for system in "$@"; do
  if [[ "$step" != send ]] && ! archive "$system"; then failed+=("$system"); continue; fi
  say "$system is archived"
  [[ "$step" == archive ]] && continue
  if send "$system"; then sent+=("$system"); else failed+=("$system"); continue; fi
  say "$system is sent as build $(number_of "$system")"
done

# Apple works on all of them at the same time.
for system in ${sent[@]+"${sent[@]}"}; do
  if give "$system"; then say "$system can be installed"; else failed+=("$system"); fi
done

[[ ${#failed[@]} -eq 0 ]] || { say "Not finished: ${failed[*]}" >&2; exit 1; }
