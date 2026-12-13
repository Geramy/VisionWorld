#!/usr/bin/env bash
# Builds the programs of the server for Ubuntu 24.04 in a container, for
# install_server.sh.
#
#   build_server.sh <amd64|arm64> <output directory> [--test]
#
# Needs docker. With --test it also builds the test suite, with address checks, and
# runs it. The output directory keeps the Nexus SDK, so the next build is quicker.
set -euo pipefail

[[ "${1:-}" =~ ^(amd64|arm64)$ && $# -ge 2 ]] || { sed -n '2,8s/^# \{0,1\}//p' "$0" >&2; exit 2; }
root="$(cd "$(dirname "$0")/../.." && pwd)"
planet="${VW_PLANET_DIR:-$root/assets-built/planet}/planet.plan"
[[ -s "$planet" ]] || { echo "There is no $planet. tools/planet makes it." >&2; exit 1; }
mkdir -p "$2"
output="$(cd "$2" && pwd)"

docker run --rm --init --platform "linux/$1" --env "TEST=${3:-}" \
  --volume "$root:/repository:ro" --volume "$output:/output" ubuntu:24.04 bash -c '
set -euo pipefail
export DEBIAN_FRONTEND=noninteractive
apt-get update -qq >/dev/null
apt-get install -y -qq ca-certificates cmake curl g++ git libpq-dev libssl-dev ninja-build \
  python3 rustup >/dev/null
git config --global --add safe.directory "*"

mkdir /source
tar -C /repository --exclude=./build --exclude=./.git --exclude=./.claude -cf - . |
  tar -C /source -xf -
version="$(cd /source/third_party/lemonade-nexus && find . -type f | sort | xargs cat |
           sha256sum | cut -c1-12)"
sdk="/output/nexus-sdk-$version"
if [[ ! -f "$sdk/definitions.txt" ]]; then
  bash /source/third_party/lemonade-nexus/build.sh linux /nexus-sdk > /output/nexus-sdk.log 2>&1 ||
    { tail -30 /output/nexus-sdk.log; exit 1; }
  rm -rf /nexus-sdk/work
  cp -r /nexus-sdk "$sdk"
fi

build() {
  cmake -S /source -G Ninja "$@" "-DVW_NEXUS_SDK_DIR=$sdk" > /tmp/configure.log 2>&1 ||
    { tail -30 /tmp/configure.log; exit 1; }
}
compile() {
  cmake --build "$@" > /tmp/build.log 2>&1 ||
    { grep -E "error|FAILED" -A6 /tmp/build.log | head -90; exit 1; }
}
if [[ "$TEST" == --test ]]; then
  build --preset debug -B /debug
  compile /debug
  # This one check of GCC makes the server too slow to keep up with its players.
  export ASAN_OPTIONS=detect_stack_use_after_return=0
  ctest --test-dir /debug --output-on-failure | grep -vE " Passed |Start " || exit 1
fi
build --preset release -B /release -DVW_BUILD_TESTS=OFF
programs="vw_keeper vw_keeper_ask vw_machine vw_desk vw_server_nexus vw_database vw_bot_nexus"
compile /release --target $programs -- -k 0
for program in $programs; do
  install -m 0755 "$(find /release/projects -type f -name "$program")" /output/
done
rm -rf /output/migrations
cp -r /source/projects/VWStorage/migrations /output/
sed -n "s/.*kProtocolVersion = \([0-9]*\);.*/\1/p" \
  /source/projects/VWShared/include/VWShared/Core/Protocol.hpp > /output/protocol
[[ -s /output/protocol ]] || { echo "Found no protocol version." >&2; exit 1; }
'
mkdir -p "$output/planet"
cp "$planet" "$root/projects/VWNature/resources/places.txt" "$output/planet/"
echo "Built for linux/$1 in $output: the programs, the planet, the tables of the database, and the protocol"
