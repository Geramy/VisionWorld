#!/usr/bin/env python3
"""Lets two players stand beside each other and talk, first as strangers and then as friends.
Strangers must be heard through the server and never straight, and friends straight.

Prints how long voices take on both ways. On one machine that is the time that the programs
need, without the way across the internet.

Usage: talking_check.py <vw_test_network> <vw_keeper> <vw_desk> <vw_server_nexus>
                        <vw_test_talker> [seconds to talk]
"""

import re
import subprocess
import sys
import tempfile
from pathlib import Path

from returning_check import running_world


def talk(world, group, friendly, seconds):
    """What both of them print. They are the same two each time, as the desk lets only a few
    newcomers in."""
    talkers = []
    for name in ("one", "other"):
        data = Path(world.root) / name
        data.mkdir(exist_ok=True)
        talkers.append(subprocess.Popen(
            [*world.command, "--data", str(data), "--friendly", friendly, "--seconds", seconds],
            stdout=subprocess.PIPE, text=True))
    outputs = [talker.communicate(timeout=120)[0] for talker in talkers]
    if any(talker.returncode for talker in talkers):
        raise RuntimeError(f"{group}: a player stopped early")
    return outputs


def count(output, way):
    return int(re.search(rf"{way}: (\d+) voices", output).group(1))


def check(root, programs, seconds):
    problems = []
    with running_world(root, programs) as world:
        for group, friendly in (("strangers", "no"), ("friends", "yes")):
            for output in talk(world, group, friendly, seconds):
                print(f"-- {group}\n{output}", end="", flush=True)
                if count(output, "Through the server") == 0:
                    problems.append(f"{group} do not hear each other through the server")
                if (count(output, "Straight") > 0) != (friendly == "yes"):
                    problems.append(f"{group}: wrong about the straight way")
    for problem in problems:
        print(f"FAIL: {problem}")
    return 1 if problems else 0


if __name__ == "__main__":
    with tempfile.TemporaryDirectory() as temporary:
        sys.exit(check(temporary, sys.argv[1:6], sys.argv[6] if len(sys.argv) > 6 else "15"))
