#!/usr/bin/env python3
"""Plays a server with bots that start with nothing but the address and the key of
its desk, as separate programs in a stand-in Nexus network on this machine.

Usage: nexus_check.py <vw_test_network> <vw_server_nexus> <vw_bot_nexus>
"""

import json
import re
import subprocess
import sys
import tempfile
from pathlib import Path


class Program:
    """A program that says when it is ready, stopped when the block ends."""

    def __init__(self, arguments, ready):
        self.arguments = arguments
        self.ready = ready

    def __enter__(self):
        self.process = subprocess.Popen(self.arguments, stdout=subprocess.PIPE, text=True)
        self.output = ""
        for line in self.process.stdout:
            self.output += line
            if self.ready in line:
                return self
        raise RuntimeError(f"{self.arguments[0]} did not start: {self.output}")

    def __exit__(self, *_):
        self.process.terminate()
        try:
            self.output += self.process.communicate(timeout=20)[0]
        except subprocess.TimeoutExpired:
            self.process.kill()
            raise


def directory(root, name):
    path = Path(root) / name
    path.mkdir()
    return str(path)


def check(root, network_program, server_program, bot_program):
    problems = []

    def visit(name, data, desk, arguments, expected):
        print(f"-- {name}", flush=True)
        command = [bot_program, "--data", data, *desk, *network_options, *arguments]
        if subprocess.run(command, timeout=120, check=False).returncode != expected:
            problems.append(f"{name} did not go as it should")

    with Program([network_program, directory(root, "network")], "--nexus") as network:
        network_options = network.output.split()
        server_data = directory(root, "server")
        server = Program(
            [server_program, "--data", server_data, "--tunnel-port", "0", "--desk-port", "0",
             "--desk-listen", "127.0.0.1", "--connections-per-device", "24",
             *network_options], "Listening")
        with server:
            port = re.search(r"port (\d+)", server.output).group(1)
            key = re.search(r"Public key: (\S+)", server.output).group(1)
            desk = ["--desk", f"127.0.0.1:{port}", "--desk-key", key]
            player = directory(root, "player")
            visit("new players", player, desk, ["--count", "20", "--seconds", "5"], 0)
            nobody = ["--desk", "127.0.0.1:1", "--desk-key", key]
            visit("the same device without the desk", player, nobody, ["--seconds", "3"], 0)
            another_key = "A" * 42 + "E"
            visit("an app that expects another server", directory(root, "other"),
                  ["--desk", f"127.0.0.1:{port}", "--desk-key", another_key], [], 2)

        network_key = json.loads(
            (Path(server_data) / "network.json").read_text(encoding="utf-8"))["genesis_pubkey"]
        if f"In the network with the key {network_key}\n" not in server.output:
            problems.append("the server did not say which network it is in")
        if server.process.returncode != 0 or "Stopped" not in server.output:
            problems.append("the server did not stop cleanly")
        if "Players: 20" not in server.output or not server.output.rstrip().endswith("Stopped"):
            problems.append("the server did not count the players")
        secret = json.loads((Path(server_data) / "identity.json").read_text(encoding="utf-8"))
        if any(str(value) in server.output for name, value in secret.items() if "priv" in name):
            problems.append("the server printed its secret")

    for problem in problems:
        print(f"FAIL: {problem}")
    return 1 if problems else 0


if __name__ == "__main__":
    with tempfile.TemporaryDirectory() as temporary:
        sys.exit(check(temporary, *sys.argv[1:4]))
