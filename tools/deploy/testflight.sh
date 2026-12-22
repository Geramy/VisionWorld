#!/usr/bin/env bash
# Archives the app, looks whether it is fit for TestFlight, and sends it there.
#
#   testflight.sh <visionos|ios|macos> [archive|check|number|send]...
#
# Without a step it archives and checks, which needs no key, no certificate and no account.
# Run it in a clean clone with the whole history, as the number of commits is the build
# number. "number" raises it when Apple has seen it already; "send" signs and uploads.
# Nothing here submits an app for review.
#
# It needs these, from the environment or from where Apple's own tools look:
#   ASC_KEY_ID      which App Store Connect key, when there are several
#   ASC_KEY_PATH    the key, or ~/.appstoreconnect/private_keys/AuthKey_<id>.p8
#   ASC_ISSUER_ID   the issuer, or the one line in ~/.appstoreconnect/issuer_id
#   VW_APPLE_TEAM   the team that signs
#   VW_PEOPLE_DIR   the folder with the people
#   VW_BUILD_NUMBER instead of a number found by itself
#   VW_WORLD_DOOR   "nexus" for an app that goes to the live world. Without it, the app knows
#                   no world. It then needs VW_NEXUS_SDK_DIR, VW_DESK and VW_DESK_KEY, see
#                   docs/Nexus.md
#   VW_LIVE_PROTOCOLS the protocols that the live world accepts, such as "9 10". An app that
#                   goes there with another one is not sent
#   VW_CMAKE_OPTIONS more options for CMake
# All but the door may also stand in CMakeUserPresets.json, which git ignores, or in
# the file that VW_PRESETS names. The check stops when it finds the address of a test server
# or the name of a test person from there in the app.
set -euo pipefail

usage() { sed -n '2,28s/^# \{0,1\}//p' "$0" >&2; exit 2; }
fail() { echo "$*" >&2; exit 1; }

here="$(cd "$(dirname "$0")" && pwd)"
root="$(cd "$here/../.." && pwd)"
system="${1:-}"
case "$system" in
  visionos) scheme=VisionWorld platform=visionOS ;;
  ios) scheme=VisionWorldPhone platform=iOS ;;
  macos) scheme=VisionWorldMac platform=macOS ;;
  *) usage ;;
esac
shift
[[ $# -gt 0 ]] || set -- archive check
presets="${VW_PRESETS:-$root/CMakeUserPresets.json}"
work="$root/build/testflight/$system"
archive="$work/VisionWorld.xcarchive"
door="${VW_WORLD_DOOR:-home}"
[[ "$door" == home || "$door" == nexus ]] || fail "VW_WORLD_DOOR is home or nexus here."

# A setting from the environment, or else from the first preset of the file.
setting() {
  if [[ -n "${!1:-}" ]]; then echo "${!1}"; return; fi
  [[ -f "$presets" ]] || return 0
  python3 - "$presets" "$1" <<'PYTHON'
import json, sys
value = json.load(open(sys.argv[1]))["configurePresets"][0].get("cacheVariables", {}).get(sys.argv[2], "")
print(value["value"] if isinstance(value, dict) else value)
PYTHON
}

find_app() {
  local apps=("$archive"/Products/Applications/*.app)
  [[ ${#apps[@]} == 1 && -d "${apps[0]}" ]] || fail "The archive holds no app, or more than one."
  echo "${apps[0]}"
}

# Apple looks at the first build of every new version for days, and at later ones only briefly.
# So the version stays, and only the owner of the account changes it here.
kept_version=0.2.0
keep_version() {
  local info version
  info="$(find_app)/Info.plist"
  [[ -f "$info" ]] || info="$(find_app)/Contents/Info.plist"
  for info in "$info CFBundleShortVersionString" \
      "$archive/Info.plist ApplicationProperties.CFBundleShortVersionString"; do
    version="$(plutil -extract "${info##* }" raw "${info% *}")"
    [[ "$version" == "$kept_version" ]] ||
      fail "This is version $version, and TestFlight stays at $kept_version. Raise only the build number."
  done
}

protocol() {
  grep -oE 'kProtocolVersion = [0-9]+' "$root/projects/VWShared/include/VWShared/Core/Protocol.hpp" |
    grep -oE '[0-9]+$'
}

# A Mac app carries its sandbox and its Keychain group in its signature, and the archive has
# none. Signed by nobody, it keeps them until Apple's signature takes them over.
keep_rights() {
  [[ "$system" == macos ]] || return 0
  sed -e "s/\$(AppIdentifierPrefix)/$(setting VW_APPLE_TEAM)./" \
    -e "s/\$(PRODUCT_BUNDLE_IDENTIFIER)/$(plutil -extract CFBundleIdentifier raw "$(find_app)/Contents/Info.plist")/" \
    "$root/projects/VWMac/resources/VisionWorldMac.entitlements" > "$work/rights.plist"
  codesign --force --options runtime --sign - --entitlements "$work/rights.plist" "$(find_app)" 2>&1
}

make_archive() {
  cd "$root"
  [[ -z "$(git status --porcelain)" ]] || fail "Commit first: the build number names a commit."
  local number extra name world=()
  number="${VW_BUILD_NUMBER:-$(git rev-list --count HEAD)}"
  rm -rf "$work"
  mkdir -p "$work"
  read -r -a extra <<< "${VW_CMAKE_OPTIONS:-}"
  # Only on demand, although the same file names the world for the owner's own builds.
  if [[ "$door" == nexus ]]; then
    for name in VW_NEXUS_SDK_DIR VW_DESK VW_DESK_KEY VW_NEXUS_SERVER VW_NEXUS_KEY; do
      world+=("-D$name=$(setting "$name")")
    done
  fi
  cmake --preset xcode -B "$work/project" ${extra[@]+"${extra[@]}"} \
    -DVW_WORLD_DOOR="$door" ${world[@]+"${world[@]}"} \
    -DVW_PEOPLE_DIR="$(setting VW_PEOPLE_DIR)" -DVW_BUILD_NUMBER="$number" \
    -DVW_SERVER_ADDRESS= -DVW_TEST_PERSON= > "$work/configure.log" ||
    fail "CMake failed, see $work/configure.log"
  echo "Archiving build $number for $platform."
  xcodebuild archive -project "$work/project/VisionWorld.xcodeproj" -scheme "$scheme" \
    -configuration Release -destination "generic/platform=$platform" \
    -derivedDataPath "$work/derived" -archivePath "$archive" CODE_SIGNING_ALLOWED=NO \
    > "$work/archive.log" 2>&1 ||
    { grep -E "error:" "$work/archive.log" | sort -u >&2; fail "See $work/archive.log"; }
  # CMake's project leaves them beside the app. With them crash reports name our lines.
  find "$work/project/projects" -name '*.app.dSYM' -prune -exec cp -R {} "$archive/dSYMs/" \;
  keep_rights
  echo "$door $(protocol)" > "$work/door"
}

check() {
  local app private=() values value name desk
  app="$(find_app)"
  keep_version
  desk="$(setting VW_DESK)"
  desk="${desk%:*}"
  if [[ "$door" == nexus ]]; then
    [[ -n "$desk" ]] || fail "VW_DESK is empty, so the app would find no world."
    grep -rqF "$desk" "$app" || fail "The app does not know the way to the live world."
  elif [[ -n "$desk" ]]; then
    private+=("$desk")
  fi
  for name in VW_SERVER_ADDRESS VW_TEST_PERSON; do
    IFS=, read -r -a values <<< "$(setting "$name")"
    for value in ${values[@]+"${values[@]}"}; do
      value="${value// /}"
      [[ -z "$value" || "$value" == 127.0.0.1* ]] || private+=("${value%:*}")
    done
  done
  "$here/check_app.py" "$app" ${private[@]+"${private[@]}"}
}

# An app that says yes to encryption of its own also has to name Apple's code for its papers, or
# Apple refuses it. Ours needs none, so it asks nothing here, and "testflight_builds.py
# encryption" answers for the build.
leave_encryption_open() {
  local info
  info="$(find_app)/Info.plist"
  [[ -f "$info" ]] || info="$(find_app)/Contents/Info.plist"
  ! plutil -extract ITSAppUsesNonExemptEncryption raw "$info" > /dev/null 2>&1 ||
    plutil -remove ITSAppUsesNonExemptEncryption "$info"
}

# Apple signs the archive only when it is sent, so its number can still change.
set_number() {
  local app info number
  app="$(find_app)"
  info="$app/Info.plist"
  [[ -f "$info" ]] || info="$app/Contents/Info.plist"
  number="${VW_BUILD_NUMBER:-}"
  [[ -n "$number" ]] || number="$("$here/testflight_builds.py" number "$system" \
    "$(plutil -extract CFBundleVersion raw "$info")")"
  plutil -replace CFBundleVersion -string "$number" "$info"
  plutil -replace ApplicationProperties.CFBundleVersion -string "$number" "$archive/Info.plist"
  echo "Build $number"
}

send() {
  local team key id issuer="${ASC_ISSUER_ID:-}" options="$work/export.plist" spoken
  keep_version
  read -r door spoken < "$work/door"
  [[ "$door" != nexus || " ${VW_LIVE_PROTOCOLS:-} " == *" $spoken "* ]] ||
    fail "The app speaks protocol $spoken, and the live world only \"${VW_LIVE_PROTOCOLS:-}\"."
  team="$(setting VW_APPLE_TEAM)"
  [[ -n "$team" ]] || fail "VW_APPLE_TEAM is empty."
  [[ "$door" != nexus ]] || leave_encryption_open
  keep_rights
  key="$("$here/store_connect.py" key)"
  id="$("$here/store_connect.py" id)"
  [[ -n "$issuer" ]] || issuer="$(tr -d '[:space:]' < "$HOME/.appstoreconnect/issuer_id")"
  rm -f "$options"
  plutil -create xml1 "$options"
  plutil -insert method -string app-store-connect "$options"
  plutil -insert destination -string upload "$options"
  plutil -insert signingStyle -string automatic "$options"
  plutil -insert teamID -string "$team" "$options"
  plutil -insert manageAppVersionAndBuildNumber -bool NO "$options"
  xcodebuild -exportArchive -archivePath "$archive" -exportPath "$work/sent" \
    -exportOptionsPlist "$options" -allowProvisioningUpdates -authenticationKeyPath "$key" \
    -authenticationKeyID "$id" -authenticationKeyIssuerID "$issuer" > "$work/send.log" 2>&1 ||
    { grep -E "error:" "$work/send.log" | sort -u >&2; fail "Not sent, see $work/send.log"; }
  echo "Sent. Apple needs some minutes before TestFlight shows it."
}

for step in "$@"; do
  case "$step" in
    archive) make_archive ;;
    check) check ;;
    number) set_number ;;
    send) send ;;
    *) usage ;;
  esac
done
