#!/bin/sh
# quick look: still.sh "1,60,120" [scale] [samples]
D=$(cd "$(dirname "$0")" && pwd)
rm -rf "$D/stills"; mkdir -p "$D/stills"
/Applications/Blender.app/Contents/MacOS/Blender -b --factory-startup --python "$D/film/build.py" -- --out "$D/stills" --frames "$1" --scale "${2:-40}" --samples "${3:-32}" ${4} 2>&1 | grep -E "Error|error|Traceback|File \"|line|: [0-9.]+ s|built|frame|towers|letters" | grep -v Deprec
