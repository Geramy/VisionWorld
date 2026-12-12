#!/usr/bin/env bash
# Builds vw_server_nexus for Ubuntu 24.04 in a container, for install_server.sh.
#
#   build_server.sh <amd64|arm64> <output directory> [--test]
#
# Needs docker. With --test it also builds the test suite, with address checks, and
# runs it. The output directory keeps the Nexus SDK, so the next build is quicker.
set -euo pipefail

[[ "${1:-}" =~ ^(amd64|arm64)$ && $# -ge 2 ]] || { sed -n '2,7s/^# \{0,1\}//p' "$0" >&2; exit 2; }
root="$(cd "$(dirname "$0")/../.." && pwd)"
mkdir -p "$2"
output="$(cd "$2" && pwd)"

docker run --rm --init --platform "linux/$1" --env "TEST=${3:-}" \
  --volume "$root:/repository:ro" --volume "$output:/output" ubuntu:24.04 bash -c '
set -euo pipefail
export DEBIAN_FRONTEND=noninteractive
apt-get update -qq >/dev/null
apt-get install -y -qq ca-certificates cmake curl g++ git libssl-dev ninja-build python3 rustup \
  >/dev/null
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
if [[ "$TEST" == --test ]]; then
  build --preset debug -B /debug
  cmake --build /debug | grep -E "error|FAILED" -A6 || true
  # This one check of GCC makes the server too slow to keep up with its players.
  export ASAN_OPTIONS=detect_stack_use_after_return=0
  ctest --test-dir /debug --output-on-failure | grep -vE " Passed |Start " || exit 1
fi
build --preset release -B /release -DVW_BUILD_TESTS=OFF
cmake --build /release --target vw_server_nexus | grep -E "error|FAILED" -A6 || true
install -m 0755 /release/projects/VWNexusNet/vw_server_nexus /output/
'
echo "Built for linux/$1: $output/vw_server_nexus"
