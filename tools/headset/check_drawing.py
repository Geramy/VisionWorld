#!/usr/bin/env python3
"""Runs the app in a simulator with Metal's own checks on, and fails when they complain.

    python3 tools/headset/check_drawing.py SIMULATOR path/to/VisionWorld.app [-Option value ...]

Without the checks a wrong call to the graphics chip often draws the right picture on a Mac
and then ends the app somewhere else. Run this after every change to drawing code. It needs
no server; further options go to the app.

It also fails when a pixel has no valid depth. A headset shows black there, and the simulator
shows what was drawn.

The checks inside shaders do not work in the simulator. On a Mac they do:
    MTL_DEBUG_LAYER=1 MTL_SHADER_VALIDATION=1 vw_frame_times -Pictures folder
"""

import argparse
import os
import re
import subprocess
import sys
import time
from pathlib import Path

APP = "com.visionworld.client"
LONGEST_START_SECONDS = 90
# Long enough for the clouds, the map and everything else to be drawn many times.
WATCH_SECONDS = 12
CHECKS = {"MTL_DEBUG_LAYER": "1"}
# Everything that hangs in the view.
SHOWN = ("-ShowClock", "YES", "-SaveFrames", "2")
PICTURE = re.compile(r"frame\S+: no valid depth in (\d+) of")
COMPLAINTS = ("failed assertion", "Invalid device", "Terminating app")


def simctl(*command, **options):
    return subprocess.run(["xcrun", "simctl", *map(str, command)], capture_output=True, text=True, **options)


def black_on_a_headset(text):
    pixels = [int(count) for count in PICTURE.findall(text)]
    if not pixels:
        return "the app saved no picture, so nobody knows whether all depths are valid"
    return f"{max(pixels)} pixels have no valid depth, so a headset shows black there" if any(pixels) else None


def is_running(process):
    try:
        os.kill(process, 0)
    except ProcessLookupError:
        return False
    return True


def complaint(text):
    return next((line for line in text.splitlines() if any(word in line for word in COMPLAINTS)), None)


def watch(simulator, options):
    """What went wrong, or None."""
    documents = Path(simctl("get_app_container", simulator, APP, "data", check=True).stdout.strip()) / "Documents"
    startup = documents / "startup.log"
    # The app can write nowhere but in its own folder.
    errors = documents / "metal-checks.txt"
    for file in (startup, errors):
        file.unlink(missing_ok=True)
    environment = os.environ | {f"SIMCTL_CHILD_{name}": value for name, value in CHECKS.items()}
    launched = simctl("launch", f"--stderr={errors}", simulator, APP, "-EnterOnLaunch", "YES", *SHOWN, *options,
                      env=environment, check=True)
    process = int(launched.stdout.split(":")[1])
    began = time.monotonic()
    first_frame = None
    while first_frame is None or time.monotonic() - first_frame < WATCH_SECONDS:
        time.sleep(0.5)
        said = errors.read_text(errors="replace") if errors.exists() else ""
        if complaint(said):
            return complaint(said)
        if not is_running(process):
            return "the app ended by itself\n" + said[-1500:]
        if first_frame is None and startup.exists() and "Drew the first frame" in startup.read_text():
            first_frame = time.monotonic()
        if first_frame is None and time.monotonic() - began > LONGEST_START_SECONDS:
            return "it never drew a frame"
    # A busy Mac writes the pictures late.
    while not PICTURE.search(said) and time.monotonic() - first_frame < LONGEST_START_SECONDS:
        time.sleep(0.5)
        said = errors.read_text(errors="replace")
    return black_on_a_headset(said)


def main():
    parser = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    parser.add_argument("simulator", help="its identifier; it must be running")
    parser.add_argument("app", type=Path)
    arguments, options = parser.parse_known_args()
    simctl("terminate", arguments.simulator, APP)
    simctl("install", arguments.simulator, arguments.app, check=True)
    try:
        trouble = watch(arguments.simulator, options)
    finally:
        simctl("terminate", arguments.simulator, APP)
    if trouble:
        sys.exit(f"Something is wrong: {trouble}")
    print(f"Metal's checks found nothing in {WATCH_SECONDS} s of drawing, and every pixel has a valid depth")


if __name__ == "__main__":
    main()
