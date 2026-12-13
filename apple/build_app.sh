#!/bin/bash
# Builds the app with CMake and puts it where VisionWorld.xcodeproj expects it, which then
# signs it. Xcode Cloud needs a project that is always there, and CMake's is not.
set -euo pipefail

root="$(cd "$(dirname "$0")/.." && pwd)"
cd "$root"
export PATH="$PATH:/opt/homebrew/bin:/usr/local/bin"
people="${VW_PEOPLE_DIR:-$(tools/downloads/get.py people)}"
command -v flatc > /dev/null || PATH="$(tools/downloads/get.py flatc-macos):$PATH"

# The settings that Xcode gives to this step would change how CMake and its project build.
env -i HOME="$HOME" PATH="$PATH" TMPDIR="${TMPDIR:-/tmp}" DEVELOPER_DIR="$DEVELOPER_DIR" \
  HTTP_PROXY="${HTTP_PROXY:-}" HTTPS_PROXY="${HTTPS_PROXY:-}" \
  VW_PEOPLE_DIR="$people" VW_BUILD_NUMBER="${CI_BUILD_NUMBER:-}" \
  tools/deploy/testflight.sh visionos archive check

archive=build/testflight/visionos/VisionWorld.xcarchive
ditto "$archive/Products/Applications/VisionWorld.app" "$TARGET_BUILD_DIR/$WRAPPER_NAME"
ditto "$archive/dSYMs" "$DWARF_DSYM_FOLDER_PATH"
