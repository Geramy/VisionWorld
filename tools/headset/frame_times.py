#!/usr/bin/env python3
"""Measures frame times on a headset or simulator that has the app installed.

Starts a server and bots on this Mac, launches the app with -MeasureFrames, waits
for its report and prints it. Build the app as RelWithDebInfo: Debug is slow, and
Release takes no server address.

A world that is always too slow shows up as a low rate and late frames, not as missed
ones, and its processor times then include waiting for the graphics chip. The
simulator reports graphics times that are far too low.
"""

import argparse
import signal
import socket
import subprocess
import sys
import tempfile
import time
from pathlib import Path

APP = "com.visionworld.client"
LONGEST_SECONDS = 180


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

    def _run(self, *command, check=True):
        subject = ["xcrun", "devicectl", "device", *command[:2], "--device", self.device]
        subprocess.run([*subject, *command[2:]], check=check, timeout=60, capture_output=True)


class Simulator:
    def __init__(self, device):
        self.device = device

    def host(self):
        return "127.0.0.1"

    def launch(self, arguments):
        self._run("launch", "--terminate-running-process", self.device, APP, *arguments)

    def read(self, name, _folder):
        home = self._run("get_app_container", self.device, APP, "data").stdout.strip()
        report = Path(home) / "Documents" / name
        return report.read_text() if report.is_file() else ""

    @staticmethod
    def _run(*command):
        return subprocess.run(["xcrun", "simctl", *command], check=True, capture_output=True, text=True)


def wait_for_report(place, folder, old):
    """Returns the newest report, which is empty or unfinished after too long."""
    give_up_at = time.monotonic() + LONGEST_SECONDS
    report = ""
    while time.monotonic() < give_up_at and not report.endswith("Done\n"):
        time.sleep(5)
        report = place.read("frame-times.txt", folder)
        report = "" if report == old else report
    return report


def measure(place, options, folder):
    programs = Path(options.build) / "projects"
    host = place.host()
    server = subprocess.Popen([programs / "VWServer/vw_server", "--listen", host, "--port", str(options.port)],
                              stdout=subprocess.DEVNULL)
    started = [server]
    try:
        time.sleep(1)
        if server.poll() is not None:
            sys.exit("The server did not start. Is the port in use?")
        started.append(subprocess.Popen(
            [programs / "VWBot/vw_bot", "--host", host, "--port", str(options.port),
             "--count", str(options.bots), "--seconds", "0"], stdout=subprocess.DEVNULL))
        old = place.read("frame-times.txt", folder)
        place.launch(["-EnterOnLaunch", "YES", "-ServerAddress", f"{host}:{options.port}",
                      "-MeasureFrames", "YES"])
        return wait_for_report(place, folder, old)
    finally:
        for program in reversed(started):
            program.send_signal(signal.SIGINT)
            program.wait(timeout=20)


def main():
    parser = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    where = parser.add_mutually_exclusive_group(required=True)
    where.add_argument("--device", help="identifier of a headset")
    where.add_argument("--simulator", help="identifier of a simulator")
    parser.add_argument("--bots", type=int, default=50, help="how many others to meet (50)")
    parser.add_argument("--port", type=int, default=7802)
    parser.add_argument("--build", default="build/release", help="where vw_server and vw_bot were built")
    options = parser.parse_args()

    place = Headset(options.device) if options.device else Simulator(options.simulator)
    with tempfile.TemporaryDirectory() as folder:
        try:
            report = measure(place, options, folder)
        except subprocess.CalledProcessError as error:
            sys.exit(f"The app did not launch: {error.stderr}")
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
