#!/usr/bin/env python3
"""Runs the fixed heavy loads: a town of 25,600 things, drawn and served.

  heavy_loads.py drawing [--save before.csv] [--against before.csv]     counts; the Mac may be busy
  heavy_loads.py times                                                  milliseconds; only on a quiet Mac
  heavy_loads.py server                                                 20, 100 and 256 bots; macOS and Linux

Build vw_heavy_loads, or vw_trusting_server and vw_bot, as RelWithDebInfo before. See docs/Performance.md.
"""

import argparse
import re
import signal
import statistics
import subprocess
import sys
import time
from pathlib import Path

import counts

TOWN = 25_600
# Things and bots. The first says what is there without a town.
SERVED = ((0, 20), (TOWN, 20), (0, 100), (TOWN, 100), (0, 256), (TOWN, 256))


def drawing(options):
    program = Path(options.build) / "projects/VWFrameTimes/vw_heavy_loads"
    wanted = ["-Time", "YES", "-Turns", "3"] if options.what == "times" else ["-Count", "YES"]
    done = subprocess.run([program, *wanted], capture_output=True, text=True, check=True).stdout
    arrived = subprocess.run([program, "-Arrive", "YES"], capture_output=True, text=True, check=True).stdout
    return {**counts.read(done), **counts.read(arrived)}


def megabytes(program):
    told = subprocess.run(["ps", "-o", "rss=", "-p", str(program.pid)], capture_output=True, text=True, check=True)
    return int(told.stdout) / 1024


def number(pattern, text):
    found = re.search(pattern, text)
    return float(found.group(1)) if found else 0.0


def told_by(server, bots):
    """What both programs say at their end, as numbers."""
    rates = [float(rate) for rate in re.findall(r"([\d.]+) kB/s", bots)]
    return {"step ms": number(r"A step took ([\d.]+) ms", server),
            "95 % ms": number(r"below ([\d.]+) ms", server),
            "longest ms": number(r"longest ([\d.]+) ms", server),
            "kB/s each": statistics.median(rates) if rates else 0.0,
            "all things after s": number(r"after ([\d.]+) s in the middle", bots),
            "latest s": number(r"and ([\d.]+) s at the latest", bots),
            "kB by then": number(r"with ([\d.]+) kB", bots)}


def serve(options, things, bots):
    programs = Path(options.build) / "projects/VWBot"
    command = [programs / "vw_trusting_server", "--port", str(options.port), "--things", str(things)]
    if options.planet:
        command += ["--planet", options.planet]
    started_at = time.monotonic()
    server = subprocess.Popen(command, stdout=subprocess.PIPE, text=True)
    try:
        for line in server.stdout:
            if line.startswith("Listening"):
                break
        else:
            sys.exit("The server did not start.")
        seconds_to_start = time.monotonic() - started_at
        row = {"start s": seconds_to_start, "MB empty": megabytes(server)}
        crowd = subprocess.Popen([programs / "vw_bot", "--port", str(options.port), "--count", str(bots), "--seconds",
                                  str(options.seconds), "--behaviour", "wander"], stdout=subprocess.PIPE, text=True)
        most = 0.0
        while crowd.poll() is None:
            most = max(most, megabytes(server))
            time.sleep(0.5)
        told = crowd.stdout.read()
    finally:
        server.send_signal(signal.SIGINT)
        said = server.communicate(timeout=60)[0]
    row |= {"MB with bots": most, **told_by(said, told)}
    good = re.search(r"(\d+) of (\d+) bots ok", told)
    print(f"# {things} things, {bots} bots: {good.group(0) if good else 'no report'}")
    return row


def table(rows):
    names = []
    for row in rows.values():
        names += [name for name in row if name not in names]
    lines = [",".join(["view", *names])]
    lines += [",".join([view, *(f"{row[name]:.10g}" if name in row else "" for name in names)]) for view, row in rows.items()]
    return "\n".join(lines) + "\n"


def compare(before, now):
    for view, row in now.items():
        for name, value in row.items():
            old = before.get(view, {}).get(name)
            if old:
                print(f"{view:28} {name:24} {old:12,.2f} -> {value:12,.2f}  {100 * (value / old - 1):+6.1f} %")


def read(path):
    """A saved table. Different scenes have different columns."""
    rows = counts.rows_of(Path(path).read_text())
    return {view: {name: float(value) for name, value in row.items() if value} for view, row in rows.items()}


def main():
    parser = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    parser.add_argument("what", choices=("drawing", "times", "server"))
    parser.add_argument("--build", default="build/release")
    parser.add_argument("--port", type=int, default=7831)
    parser.add_argument("--seconds", type=int, default=30, help="how long the bots stay")
    parser.add_argument("--planet", help="the folder of the real planet; else a smooth ball")
    parser.add_argument("--save", help="keep the table in this file")
    parser.add_argument("--against", help="a table from before, to compare with")
    options = parser.parse_args()
    rows = ({f"{things} things {bots} bots": serve(options, things, bots) for things, bots in SERVED}
            if options.what == "server" else drawing(options))
    print(table(rows), end="")
    if options.save:
        Path(options.save).write_text(table(rows))
    if options.against:
        compare(read(options.against), rows)


if __name__ == "__main__":
    main()
