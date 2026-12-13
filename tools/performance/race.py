#!/usr/bin/env python3
"""Says whether whole pictures got faster: two versions of vw_frame_times take turns, drawing as a headset does.

  race.py PROGRAM OLD_PROGRAM [--view town crowd] [--rounds 8]

Each program needs the files beside it: copy its folder before you change something. See docs/Performance.md.
"""

import argparse
import csv
import math
import statistics
import subprocess
import sys

VIEWS = ("open land", "far land", "far hills", "crowd", "town", "server shore", "face")
# All times are given as if the fixed piece of work took so long. Change it, and no old number fits any more.
FIXED_WORK_MS = 0.12
# So often chance alone may call a change sure.
MISTAKES = 0.01


def read(text):
    """Milliseconds of each view at the clock at which all versions are compared."""
    rows = csv.DictReader(line for line in text.splitlines() if line)
    return {row["view"]: float(row["fixed works"]) * FIXED_WORK_MS for row in rows}


def is_sure(shares):
    """Whether so many rounds agree that chance would hardly do it, were both versions equally fast."""
    rounds = len(shares)
    against = rounds - max(sum(share < 0 for share in shares), sum(share > 0 for share in shares))
    by_chance = 2 * sum(math.comb(rounds, count) for count in range(against + 1)) / 2 ** rounds
    return by_chance < MISTAKES


def middle_half(times):
    if len(times) < 2:
        return times[0], times[0]
    low, _, high = statistics.quantiles(times, n=4, method="inclusive")
    return low, high


def told(rounds):
    """A line for each view. `rounds` holds pairs of what read() gave for the old and the new program."""
    lines = [f"{'ms a picture':14} {'before (middle half)':>23} {'now (middle half)':>23}"]
    for view in rounds[0][0]:
        sides = [[side[view] for side in both] for both in zip(*rounds)]
        shares = [now / before - 1 for before, now in zip(*sides)]
        times = " ".join("{:9.3f} ({:.3f}-{:.3f})".format(statistics.median(side), *middle_half(side))
                         for side in sides)
        verdict = "sure" if is_sure(shares) else "NOT sure"
        lines.append(f"{view:14} {times} {100 * statistics.median(shares):+6.1f} %  {verdict}")
    return "\n".join(lines)


def drawn(program, options):
    command = [program, "-Pace", str(options.pictures), "-AsHeadset", "YES", "-View", ",".join(options.view)]
    done = subprocess.run(command, capture_output=True, text=True)
    if done.returncode != 0 or "fixed works" not in done.stdout:
        sys.exit(f"{program} cannot take part; is it older than this race? {done.stderr.strip()[-300:]}")
    times = read(done.stdout)
    if missing := set(options.view) - times.keys():
        sys.exit(f"{program} has no view called {', '.join(sorted(missing))}")
    return times


def main():
    parser = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    parser.add_argument("program")
    parser.add_argument("old_program")
    parser.add_argument("--view", nargs="+", default=list(VIEWS))
    parser.add_argument("--rounds", type=int, default=8)
    parser.add_argument("--pictures", type=int, default=80, help="of each view in each round")
    options = parser.parse_args()
    rounds = []
    for number in range(options.rounds):
        # Each is as often the first as the second one.
        order = [options.old_program, options.program][::-1 if number % 2 else 1]
        times = [drawn(program, options) for program in order]
        rounds.append(times[::-1] if number % 2 else times)
    print(told(rounds))


if __name__ == "__main__":
    main()
