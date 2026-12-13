#!/bin/sh
# Rebuilds the film: frames, sound, MP4. Stop it at any time; it carries on from
# the last finished frame. Delete frames/ to render from scratch after a change.
set -e
D=$(cd "$(dirname "$0")" && pwd)
BLENDER=${BLENDER:-/Applications/Blender.app/Contents/MacOS/Blender}
FFMPEG=${FFMPEG:-/opt/homebrew/bin/ffmpeg}
mkdir -p "$D/frames"
"$BLENDER" -b --factory-startup --python-exit-code 1 --python "$D/film/build.py" -- --out "$D/frames" --samples "${SAMPLES:-110}"
"$BLENDER" -b --factory-startup --python-exit-code 1 --python "$D/film/sound.py" -- "$D/sound.wav"
"$FFMPEG" -v error -y -framerate 30 -i "$D/frames/f_%04d.png" -i "$D/sound.wav" \
  -vf "scale=out_color_matrix=bt709:out_range=tv,format=yuv420p" -c:v libx264 -preset slow -crf 14 -profile:v high \
  -colorspace bt709 -color_primaries bt709 -color_trc bt709 -c:a aac -b:a 256k \
  -map_metadata -1 -metadata title="Nexus Vision World" -movflags +faststart "$D/vision_world_intro.mp4"
echo "$D/vision_world_intro.mp4"
