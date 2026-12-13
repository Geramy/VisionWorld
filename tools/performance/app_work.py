#!/usr/bin/env python3
"""Counts what one picture costs the whole app in a simulator: a visit of three quarters of a minute.

It starts a server and 20 others on this Mac. Only a count of instructions is printed, as times
depend on what else the Mac does. The app must be installed, built as RelWithDebInfo.
"""

import argparse
import ctypes
import re
import sys
import time
from pathlib import Path

sys.path.insert(0, str(Path(__file__).resolve().parents[1] / "headset"))
from frame_times import Simulator, world  # noqa: E402

LONGEST_SECONDS = 150
# The log has such a line every 20 seconds.
PIECE = re.compile(r"Last \d+ seconds[^:]*: ([\d.]+) Hz, (\d+) frames.*?processor half ([\d.]+) ms.*?up to (\d+) others")


class Usage(ctypes.Structure):
    """rusage_info_v4 of libproc.h."""
    _fields_ = [("uuid", ctypes.c_uint8 * 16), ("before", ctypes.c_uint64 * 29),
                ("instructions", ctypes.c_uint64), ("rest", ctypes.c_uint64 * 5)]


def instructions(program):
    usage = Usage()
    if ctypes.CDLL(None).proc_pid_rusage(program, 4, ctypes.byref(usage)) != 0:
        sys.exit("The app is gone.")
    return usage.instructions


def last_launch(place):
    """What the newest launch wrote into the log. Its first line has the time, so no two are alike."""
    log = place.read("startup.log", None)
    return log[log.rfind("\n", 0, max(log.rfind("Started version"), 0)) + 1:]


def wait_for(place, program, count, earlier, give_up_at):
    """The pieces in the log and what the app had done by then, as soon as there are `count`."""
    while time.monotonic() < give_up_at:
        done = instructions(program)
        launch = last_launch(place)
        found = [] if launch.split("\n", 1)[0] == earlier else PIECE.findall(launch)
        if len(found) >= count:
            return found, done
        time.sleep(0.1)
    sys.exit("The app never wrote how evenly its frames came.")


def main():
    parser = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    parser.add_argument("--simulator", required=True, help="identifier of a simulator")
    parser.add_argument("--port", type=int, default=7803)
    parser.add_argument("--build", default="build/release", help="where vw_server and vw_bot were built")
    options = parser.parse_args()

    place = Simulator(options.simulator)
    with world(options.build, place.host(), options.port, 20) as address:
        earlier = last_launch(place).split("\n", 1)[0]
        program = place.launch(["-EnterOnLaunch", "YES", "-ServerAddress", address])
        try:
            give_up_at = time.monotonic() + LONGEST_SECONDS
            _, before = wait_for(place, program, 1, earlier, give_up_at)
            found, after = wait_for(place, program, 2, earlier, give_up_at)
        finally:
            place.stop()
    hertz, frames, milliseconds, others = found[1]
    print(f"# {hertz} Hz, processor half {milliseconds} ms, up to {others} others")
    print("view,thousand instructions")
    print(f"app in a simulator,{(after - before) / int(frames) / 1000:.0f}")


if __name__ == "__main__":
    main()
