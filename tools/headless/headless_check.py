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


def visit(bot, port, arguments):
    # Fifty bots of the debug build take 24 s alone, and up to a minute beside other builds.
    return subprocess.run([bot, "--port", port, *arguments], timeout=120, check=False).returncode


def main(server_program, bot_program):
    problems = []
    with Server(server_program, "--port", "0") as server:
        for name, arguments, expected in VISITS:
            print(f"-- {name}", flush=True)
            if visit(bot_program, server.port, arguments) != expected:
                problems.append(f"{name} did not go as it should")
    if server.process.returncode != 0 or "Stopped" not in server.output:
        problems.append("the server did not stop cleanly")
    if "Players: 0" not in server.output:
        problems.append("the server kept players who had left")

    print("-- nobody home", flush=True)
    if visit(bot_program, server.port, ["--count", "1", "--seconds", "1"]) != 2:
        problems.append("bots did not notice that the server was gone")

    for problem in problems:
        print(f"FAIL: {problem}")
    return 1 if problems else 0


if __name__ == "__main__":
    sys.exit(main(*sys.argv[1:3]))
