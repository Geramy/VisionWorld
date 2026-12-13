#!/usr/bin/env python3
"""Measures frame times on a headset or simulator that has the app installed.

Starts a server and bots on this Mac, launches the app with -MeasureFrames, waits
for its report and prints it. When the app crashes it says at once where. Build the
app as RelWithDebInfo: Debug is slow, and Release takes no server address.

A world that is always too slow shows up as a low rate and late frames, not as missed
ones, and its processor times then include waiting for the graphics chip. The
simulator reports graphics times that are far too low.
"""

import argparse
import contextlib
import json
import re
import signal
import socket
import subprocess
import sys
import tempfile
import time
from pathlib import Path

APP = "com.visionworld.client"
LONGEST_SECONDS = 300
PLANET = "assets-built/planet"
MAC_CRASHES = Path.home() / "Library/Logs/DiagnosticReports"


class Headset:
    """A real device. The wearer must have it on and unlocked."""

    def __init__(self, device):
        self.device = device

    def host(self):
        # No packet is sent: this only asks which address leads out of the Mac.
        with socket.socket(socket.AF_INET, socket.SOCK_DGRAM) as probe:
            probe.connect(("192.0.2.1", 9))
            return probe.getsockname()[0]

    def launch(self, arguments):
        self._run("process", "launch", "--terminate-existing", APP, "--", *arguments)

    def read(self, name, folder):
        copy = Path(folder) / name
        self._run("copy", "from", "--domain-type", "appDataContainer", "--domain-identifier", APP,
                  "--source", f"Documents/{name}", "--destination", str(copy), check=False)
        return copy.read_text() if copy.is_file() else ""

    def crashes(self, folder):
        """Names of the app's crash reports. None when the headset did not say."""
        listing = Path(folder) / "files.json"
        listing.unlink(missing_ok=True)
        self._run("info", "files", "--domain-type", "systemCrashLogs", "--search", "VisionWorld",
                  "--json-output", str(listing), check=False)
        if not listing.is_file():
            return None
        return set(re.findall(r"VisionWorld-[\w.-]+\.ips", listing.read_text()))

    def read_crash(self, name, folder):
        copy = Path(folder) / name
        self._run("copy", "from", "--domain-type", "systemCrashLogs", "--source", name,
                  "--destination", str(copy), check=False)
        return copy.read_text() if copy.is_file() else ""

    def _run(self, *command, check=True):
        subject = ["xcrun", "devicectl", "device", *command[:2], "--device", self.device]
        subprocess.run([*subject, *command[2:]], check=check, timeout=60, capture_output=True)


class Simulator:
    def __init__(self, device):
        self.device = device

    def host(self):
        return "127.0.0.1"

    def launch(self, arguments):
        """Returns the number of the program."""
        told = self._run("launch", "--terminate-running-process", self.device, APP, *arguments).stdout
        return int(told.rsplit(":", 1)[1])

    def stop(self):
        self._run("terminate", self.device, APP)

    def read(self, name, _folder):
        home = self._run("get_app_container", self.device, APP, "data").stdout.strip()
        report = Path(home) / "Documents" / name
        return report.read_text() if report.is_file() else ""

    def crashes(self, _folder):
        return {report.name for report in MAC_CRASHES.glob("VisionWorld-*.ips")}

    def read_crash(self, name, _folder):
        return (MAC_CRASHES / name).read_text()

    @staticmethod
    def _run(*command):
        return subprocess.run(["xcrun", "simctl", *command], check=True, capture_output=True, text=True)


class Crashed(Exception):
    pass


def describe_crash(report):
    """Where the app was: the thread that crashed, down to our own code."""
    crash = json.loads(report.split("\n", 1)[1])
    thread = crash["threads"][crash["faultingThread"]]
    lines = [f"{crash['exception']['type']} on thread {thread.get('name') or thread.get('queue', '?')}"]
    lines += [f"  {message}" for texts in crash.get("asi", {}).values() for message in texts]
    for frame in thread["frames"][:25]:
        image = crash["usedImages"][frame["imageIndex"]].get("name", "?")
        line = f" ({frame['sourceFile']}:{frame['sourceLine']})" if "sourceFile" in frame else ""
        lines.append(f"  {image}  {frame.get('symbol', hex(frame['imageOffset']))}{line}")
    return "\n".join(lines)


def wait_for_report(place, folder, old, old_crashes):
    """Returns the newest report, which is empty or unfinished after too long."""
    give_up_at = time.monotonic() + LONGEST_SECONDS
    report = ""
    while time.monotonic() < give_up_at and not report.endswith("Done\n"):
        time.sleep(5)
        crashes = place.crashes(folder)
        if crashes is not None and old_crashes is not None and crashes - old_crashes:
            raise Crashed(describe_crash(place.read_crash(max(crashes - old_crashes), folder)))
        report = place.read("frame-times.txt", folder)
        report = "" if report == old else report
    return report


@contextlib.contextmanager
def world(build, host, port, bots, planet=PLANET):
    """A server of its own with `bots` people in it."""
    programs = Path(build) / "projects"
    server = subprocess.Popen(
        [programs / "VWServer/vw_server", "--listen", host, "--port", str(port),
         "--unencrypted-test", "yes", "--planet", planet], stdout=subprocess.DEVNULL)
    started = [server]
    try:
        time.sleep(1)
        if server.poll() is not None:
            sys.exit("The server did not start. Is the port in use?")
        started.append(subprocess.Popen(
            [programs / "VWBot/vw_bot", "--host", host, "--port", str(port),
             "--count", str(bots), "--seconds", "0"], stdout=subprocess.DEVNULL))
        yield f"{host}:{port}"
    finally:
        for program in reversed(started):
            program.send_signal(signal.SIGINT)
            program.wait(timeout=20)


def measure(place, options, folder):
    with world(options.build, place.host(), options.port, options.bots, options.planet) as address:
        old = place.read("frame-times.txt", folder)
        old_crashes = place.crashes(folder)
        place.launch(["-EnterOnLaunch", "YES", "-ServerAddress", address, "-MeasureFrames", "YES"])
        return wait_for_report(place, folder, old, old_crashes)


def main():
    parser = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    where = parser.add_mutually_exclusive_group(required=True)
    where.add_argument("--device", help="identifier of a headset")
    where.add_argument("--simulator", help="identifier of a simulator")
    parser.add_argument("--bots", type=int, default=50, help="how many others to meet (50)")
    parser.add_argument("--port", type=int, default=7802)
    parser.add_argument("--build", default="build/release", help="where vw_server and vw_bot were built")
    parser.add_argument("--planet", default=PLANET,
                        help="holds planet.plan and places.txt; \"\" for a smooth ball")
    options = parser.parse_args()

    place = Headset(options.device) if options.device else Simulator(options.simulator)
    with tempfile.TemporaryDirectory() as folder:
        try:
            report = measure(place, options, folder)
        except subprocess.CalledProcessError as error:
            sys.exit(f"The app did not launch: {error.stderr}")
        except Crashed as crash:
            print(place.read("startup.log", folder))
            sys.exit(f"The app crashed: {crash}")
        except subprocess.TimeoutExpired:
            sys.exit("The headset does not answer. Is it on, worn and unlocked?")
        if report.endswith("Done\n"):
            print(report)
            return 0
        print(report or "There is no report. This is how the launch went:")
        print(place.read("startup.log", folder))
        return 1


if __name__ == "__main__":
    sys.exit(main())
