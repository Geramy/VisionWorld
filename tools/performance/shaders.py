#!/usr/bin/env python3
"""Says which shaders cost most, or which got dearer or cheaper since another run.

  shaders.py PROGRAM --keep before.csv        measures, shows the list and keeps the numbers
  shaders.py PROGRAM --before before.csv      measures again and names what changed
  shaders.py PROGRAM --counts --before ...    compares only counts of instructions, so the Mac may be busy
  shaders.py before.csv after.csv             compares two runs that were kept

PROGRAM is vw_frame_times. race.py says what a change does to whole pictures. See docs/Shaders.md.
"""

import argparse
import subprocess
import sys
from pathlib import Path

from shader_table import Run, changes, ranking


def measured(options):
    command = [options.program, "-EachShader", "YES", "-Turns", str(options.turns)]
    command += ["-View", options.view] if options.view else []
    command += ["-Counts", "YES"] if options.counts else []
    done = subprocess.run(command, capture_output=True, text=True)
    if done.returncode != 0:
        sys.exit(f"Could not measure: {(done.stderr or done.stdout).strip()[-500:]}")
    return done.stdout


def main():
    parser = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    parser.add_argument("program", help="vw_frame_times, or the kept numbers of a run")
    parser.add_argument("after", nargs="?", help="the kept numbers of a later run")
    parser.add_argument("--before", help="the kept numbers to compare with")
    parser.add_argument("--keep", help="where to keep the numbers of this run")
    parser.add_argument("--view", help="only this view, such as town")
    parser.add_argument("--turns", type=int, default=40)
    parser.add_argument("--counts", action="store_true", help="count instructions and take no times")
    options = parser.parse_args()
    if options.after:
        before, text = options.program, Path(options.after).read_text()
    elif options.program.endswith(".csv"):
        before, text = options.before, Path(options.program).read_text()
    else:
        before, text = options.before, measured(options)
    if options.keep:
        Path(options.keep).write_text(text)
    now = Run.read(text)
    print(changes(Run.read(Path(before).read_text()), now) if before else ranking(now))


if __name__ == "__main__":
    main()
