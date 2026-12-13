#!/usr/bin/env python3
"""Tests the physics, plays its benchmark scenes and keeps the numbers.

  physics_bench.py BUILD_FOLDER [--keep] [--yardsticks] [--threads N] [SCENE...]

One command for the whole loop: change something, run it, and keep the change only when a scene
got faster by more than the noise and every test still passes. --keep adds the lines to
results.csv, which belongs into the same commit. To tell noise from progress, give two build
folders with a comma between them: their scenes then take turns, and the last column says how
much faster the second one is.
"""

import argparse
import csv
import platform
import statistics
import subprocess
import sys
from pathlib import Path

HERE = Path(__file__).resolve().parent
RESULTS = HERE / "results.csv"
COLUMNS = ["commit", "machine", "engine", "settings", "scene", "bodies", "median ms", "p99 ms",
           "worst ms", "awake", "below ground", "farthest moved m", "off the way m",
           "fingerprint", "stages ms in all"]
ROUNDS = 5


def machine():
    if platform.system() == "Darwin":
        return subprocess.check_output(["sysctl", "-n", "machdep.cpu.brand_string"], text=True).strip()
    for line in Path("/proc/cpuinfo").read_text(encoding="utf-8").splitlines():
        if line.startswith("model name"):
            return line.split(":", 1)[1].strip()
    return platform.machine()


def commit():
    run = subprocess.run(["git", "-C", HERE, "describe", "--always", "--dirty"],
                         capture_output=True, text=True, check=False)
    return run.stdout.strip() or "unknown"


def program(build, name):
    found = [path for path in Path(build).rglob(name) if path.is_file()]
    if not found:
        sys.exit(f"{name} is not in {build}. Build it first: cmake --build {build} --target {name}")
    return str(found[0])


def play(path, scenes, threads):
    run = subprocess.run([path, *scenes], capture_output=True, text=True, check=True,
                         env={"VW_THREADS": str(threads)})
    sys.stderr.write(run.stderr)
    return list(csv.reader(run.stdout.splitlines()))


def compare(builds, scenes, threads):
    """Old and new take turns, so that whatever else the machine does meets both."""
    medians = [{}, {}]
    for _ in range(ROUNDS):
        for side, build in enumerate(builds):
            for line in play(program(build, "vw_physics_bench"), scenes, threads):
                medians[side].setdefault(line[2], []).append(float(line[4]))
    for scene, before in medians[0].items():
        after = medians[1][scene]
        gain = 1.0 - statistics.median(after) / statistics.median(before)
        noise = (max(before) - min(before)) / statistics.median(before)
        print(f"{scene:12} {statistics.median(before):8.4f} -> {statistics.median(after):8.4f} ms"
              f"  {gain:+7.1%} faster, noise {noise:.1%}")


def main():
    parser = argparse.ArgumentParser(description=__doc__.split("\n")[0])
    parser.add_argument("build")
    parser.add_argument("scenes", nargs="*")
    parser.add_argument("--keep", action="store_true")
    parser.add_argument("--yardsticks", action="store_true")
    parser.add_argument("--threads", type=int, default=1)
    options = parser.parse_args()

    builds = options.build.split(",")
    if subprocess.run([program(builds[-1], "VWPhysicsTests"), "--gtest_brief=1"], check=False).returncode:
        sys.exit("The tests fail, so no time counts.")
    if len(builds) == 2:
        compare(builds, options.scenes, options.threads)
        return

    names = ["vw_physics_bench"]
    if options.yardsticks:
        names += ["vw_physics_bench_jolt", "vw_physics_bench_box3d"]
    lines = [[commit(), machine(), *line] for name in names
             for line in play(program(builds[0], name), options.scenes, options.threads)]
    for line in lines:
        print(f"{line[2]:10} {line[3]:22} {line[4]:10} median {line[6]:>8} worst {line[8]:>8} ms"
              f"  awake {line[9]:>4} below {line[10]} moved {line[11]} missed {line[12]}")
    if options.keep:
        is_new = not RESULTS.exists()
        with RESULTS.open("a", encoding="utf-8", newline="") as file:
            writer = csv.writer(file, lineterminator="\n")
            if is_new:
                writer.writerow(COLUMNS)
            writer.writerows(lines)


if __name__ == "__main__":
    main()
