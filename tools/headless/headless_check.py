#!/usr/bin/env python3
"""Plays a real server with real bots, as separate programs over the network.

Usage: headless_check.py <vw_server> <vw_bot>
"""

import re
import subprocess
import sys

VISITS = [
    ("a mixed crowd", ["--count", "20", "--seconds", "10"], 0),
    ("a crowd that needs several packets", ["--count", "50", "--seconds", "10"], 0),
    ("travellers who need new land", ["--count", "10", "--seconds", "10", "--behaviour", "travel"], 0),
    ("cheaters", ["--count", "3", "--seconds", "20", "--behaviour", "teleport"], 0),
]


class Server:
    """A server on a free port, stopped when the block ends."""

    def __init__(self, program, *arguments, environment=None):
        self.command = [program, *arguments]
        self.environment = environment

    def __enter__(self):
        # With a buffer, the lines after the first could get lost between here and the end.
        self.process = subprocess.Popen(
            self.command, stdout=subprocess.PIPE, bufsize=0, env=self.environment)
        self.output = ""
        for line in self.process.stdout:
            self.output += line.decode()
            if ready := re.match(r"Listening on .*:(\d+)$", line.decode()):
                self.port = ready.group(1)
                return self
        self.process.wait()
        raise RuntimeError("the server did not start")

    def __exit__(self, *_):
        self.process.terminate()
        try:
            self.output += self.process.communicate(timeout=10)[0].decode()
        except subprocess.TimeoutExpired:
            self.process.kill()
            raise

    def steps(self):
        """How many steps it made while there were players, and how many were due. Only
        after the end."""
        found = re.search(r"^Made (\d+) of (\d+) steps", self.output, re.MULTILINE)
        return int(found.group(1)), int(found.group(2))


def visit(bot, port, arguments, output=sys.stdout):
    """What the bots returned, and how many pictures of the world they got to see together.
    What they print goes to `output`."""
    # Fifty bots of the debug build take 24 s alone, and up to a minute beside other builds.
    done = subprocess.run([bot, "--port", port, *arguments], stdout=subprocess.PIPE, text=True,
                          timeout=120, check=False)
    print(done.stdout, end="", file=output, flush=True)
    pictures = re.search(r"^The server made (\d+) pictures", done.stdout, re.MULTILINE)
    return done.returncode, int(pictures.group(1)) if pictures else 0


def main(server_program, bot_program):
    problems = []
    pictures = 0
    with Server(server_program, "--port", "0") as server:
        for name, arguments, expected in VISITS:
            print(f"-- {name}", flush=True)
            result, seen = visit(bot_program, server.port, arguments)
            pictures += seen
            if result != expected:
                problems.append(f"{name} did not go as it should")
    if server.process.returncode != 0 or "Stopped" not in server.output:
        problems.append("the server did not stop cleanly")
    if "Players: 0" not in server.output:
        problems.append("the server kept players who had left")
    # Each bot is compared with what they all got, so this finds what nobody got. Whether the
    # server makes all its steps in time is for pace_check.py.
    steps, _ = server.steps()
    if pictures < 0.9 * steps:
        problems.append(f"the bots got {pictures} pictures of the {steps} steps of the server")

    print("-- nobody home", flush=True)
    if visit(bot_program, server.port, ["--count", "1", "--seconds", "1"])[0] != 2:
        problems.append("bots did not notice that the server was gone")

    for problem in problems:
        print(f"FAIL: {problem}")
    return 1 if problems else 0


if __name__ == "__main__":
    sys.exit(main(*sys.argv[1:3]))
