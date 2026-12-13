#!/usr/bin/env python3
"""Compares what drawing asks of both chips with a baseline that is kept in this folder.

It counts and does not time, so it may run while the Mac is busy. It says nothing as long as
nothing is worse. `--renew` measures a new baseline; see docs/Performance.md.
"""

import argparse
import datetime
import statistics
import subprocess
import sys
from pathlib import Path

import counts

BASELINES = Path(__file__).resolve().parent / "baseline"
REPOSITORY = Path(__file__).resolve().parents[2]
# So many runs of one version show how far its counts lie apart.
RUNS_TO_RENEW = 5
# What is worse has to be so in each of them.
RUNS_TO_BE_SURE = 3


def route(options):
    return [options.route, "-CountWork", "YES"]


def moving(options):
    return [options.moving]


def app(options):
    return [sys.executable, Path(__file__).with_name("app_work.py"), "--simulator", options.simulator,
            "--build", options.build]


def run(command):
    done = subprocess.run(command, capture_output=True, text=True)
    if done.returncode != 0:
        sys.exit(f"Could not count: {(done.stderr or done.stdout).strip()[-500:]}")
    return counts.read(done.stdout)


def git(*command):
    return subprocess.run(["git", "-C", REPOSITORY, *command], check=True, capture_output=True, text=True).stdout


def found_worse(command, baseline):
    """What is worse in every one of some runs, with the numbers of the last."""
    text = baseline.read_text()
    before, allowed = counts.read(text), counts.allowed(text)
    found = {}
    for _ in range(RUNS_TO_BE_SURE):
        again = {(each.view, each.count): each for each in counts.worse(before, run(command), allowed)}
        found = {key: again[key] for key in again if not found or key in found}
        if not found:
            break
    return list(found.values())


def renew(command, baseline):
    tables = [run(command) for _ in range(RUNS_TO_RENEW)]
    middle = {view: {name: statistics.median(table[view][name] for table in tables) for name in row}
              for view, row in tables[0].items()}
    commit = git("rev-parse", "--short=8", "HEAD").strip()
    baseline.write_text(counts.write(middle, counts.spread(tables), commit, datetime.date.today()))
    print(f"{baseline.name} now holds {commit}")


def main():
    parser = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    parser.add_argument("--route", help="the program vw_frame_times, to count each view of the route")
    parser.add_argument("--moving", help="the program vw_moving_work, to count moving the world without drawing it")
    parser.add_argument("--simulator", help="identifier of a simulator, to count a visit with the installed app")
    parser.add_argument("--build", default="build/release", help="where vw_server and vw_bot were built")
    parser.add_argument("--since", help="the last commit that was fine, to name fewer commits")
    parser.add_argument("--renew", action="store_true", help="keep what this version needs as the new baseline")
    options = parser.parse_args()
    chosen = [(command(options), BASELINES / name)
              for command, name, wanted in ((route, "route.csv", options.route), (moving, "moving.csv", options.moving),
                                            (app, "app.csv", options.simulator))
              if wanted]
    if not chosen:
        parser.error("give --route, --moving or --simulator")

    if options.renew:
        for command, baseline in chosen:
            renew(command, baseline)
        return 0

    is_worse = False
    for command, baseline in chosen:
        found = found_worse(command, baseline)
        if found:
            is_worse = True
            print(f"More work than {counts.commit_of(baseline)} needed, beyond its spread ({baseline.name}):")
            print("\n".join(f"  {each}" for each in found))
            print("Landed since then:")
            print(git("log", "--format=  %h %s", f"{options.since or counts.commit_of(baseline)}..HEAD",
                      "--", "projects", "CMakeLists.txt").rstrip() or "  nothing in projects")
    return 1 if is_worse else 0


if __name__ == "__main__":
    sys.exit(main())
