#!/bin/bash
# Xcode Cloud runs this after archiving. When it fails, so does the build.
set -euo pipefail
[[ "${CI_XCODEBUILD_ACTION:-}" == archive && "${CI_XCODEBUILD_EXIT_CODE:-0}" == 0 ]] || exit 0
"$CI_PRIMARY_REPOSITORY_PATH/tools/deploy/check_app.py" \
  "$CI_ARCHIVE_PATH/Products/Applications/VisionWorld.app"
