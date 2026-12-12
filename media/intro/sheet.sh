#!/bin/sh
# contact sheet of the stills: sheet.sh [columns]
D=$(cd "$(dirname "$0")" && pwd)
N=$(ls "$D"/stills/f_????.png | wc -l); C=${1:-2}; R=$(( (N + C - 1) / C ))
/opt/homebrew/bin/ffmpeg -v error -y -pattern_type glob -i "$D/stills/f_????.png" -vf "scale=${2:-960}:-1,tile=${C}x${R}:padding=6" -frames:v 1 -update 1 "$D/sheet.png"
