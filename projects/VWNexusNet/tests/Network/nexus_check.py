#!/usr/bin/env python3
"""Plays a server with bots that start with nothing but the address and the key of
its desk. The keeper of the group, the desk and the server are separate programs, as
on a real server, in a stand-in Nexus network on this machine.

Usage: nexus_check.py <vw_test_network> <vw_keeper> <vw_desk> <vw_server_nexus>
                      <vw_bot_nexus>
"""

import getpass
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
        self.input = None

    def __enter__(self):
        self.process = subprocess.Popen(self.arguments, stdin=self.input, stdout=subprocess.PIPE,
                                        text=True)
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


def secrets_in(root, output):
    """Which programs have their secret in what they all printed."""
    found = []
    for file in Path(root).rglob("*.json"):
        if file.name in ("identity.json", "desk.json"):
            saved = json.loads(file.read_text(encoding="utf-8"))
            if any(str(value) in output for name, value in saved.items() if "priv" in name):
                found.append(file.parent.name)
    return found


def can_read_memory(program):
    """Whether another program of the same user can, which counts on Linux only."""
    try:
        with open(f"/proc/{program.process.pid}/mem", "rb"):
            return True
    except (FileNotFoundError, PermissionError):
        return False


def check(root, network_program, keeper_program, desk_program, server_program, bot_program):
    problems = []

    def visit(name, data, desk, arguments, expected):
        print(f"-- {name}", flush=True)
        command = [bot_program, "--data", data, *desk, *network_options, *arguments]
        if subprocess.run(command, timeout=120, check=False).returncode != expected:
            problems.append(f"{name} did not go as it should")

    def play(desk_output, key):
        port = re.search(r"port (\d+)", desk_output).group(1)
        desk = ["--desk", f"127.0.0.1:{port}", "--desk-key", key]
        player = directory(root, "player")
        visit("new players", player, desk, ["--count", "24", "--behaviour", "show", "--seconds", "5"], 0)
        nobody = ["--desk", "127.0.0.1:1", "--desk-key", key]
        visit("the same device without the desk", player, nobody, ["--seconds", "3"], 0)
        another_key = "A" * 42 + "E"
        visit("an app that expects another world", directory(root, "other"),
              ["--desk", f"127.0.0.1:{port}", "--desk-key", another_key], [], 2)

    with Program([network_program, directory(root, "network")], "--nexus") as network:
        network_options = network.output.split()
        socket = str(Path(root) / "keeper.sock")
        me = getpass.getuser()
        server_data = directory(root, "server")
        keeper = Program([keeper_program, "--data", directory(root, "keeper"), "--socket", socket,
                          "--desk-user", me, "--world-user", me, *network_options], "Keeping")
        desk = Program([desk_program, "--data", directory(root, "desk"), "--keeper", socket,
                        "--listen", "127.0.0.1", "--port", "0"], "Listening")
        server = Program([server_program, "--data", server_data, "--keeper", socket,
                          "--tunnel-port", "0", "--planet", "", "--connections-per-device", "24",
                          *network_options], "Listening")
        # The server gets its place once the keeper is there, whoever starts first.
        with keeper, server, desk:
            if can_read_memory(keeper):
                problems.append("the key of the keeper can be read from its memory")
            play(desk.output, re.search(r"Public key: (\S+)", keeper.output).group(1))

        programs = {"the keeper": keeper, "the desk": desk, "the server": server}
        network_key = json.loads(
            (Path(server_data) / "network.json").read_text(encoding="utf-8"))["genesis_pubkey"]
        if f"In the network with the key {network_key}\n" not in server.output:
            problems.append("the server did not say which network it is in")
        for name, program in programs.items():
            if program.process.returncode != 0 or not program.output.rstrip().endswith("Stopped"):
                problems.append(f"{name} did not stop cleanly")
        if "Players: 24" not in server.output:
            problems.append("the server did not count the players")
        output = "".join(program.output for program in programs.values())
        # The stand-in network counts its invites up from here.
        if re.search(r"\b100000\d\d\b", output):
            problems.append("an invite was printed")
        problems += [f"the secret of {name} was printed" for name in secrets_in(root, output)]

    for problem in problems:
        print(f"FAIL: {problem}")
    return 1 if problems else 0


if __name__ == "__main__":
    with tempfile.TemporaryDirectory() as temporary:
        sys.exit(check(temporary, *sys.argv[1:6]))
