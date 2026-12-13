#!/usr/bin/env python3
"""Stops a player as a headset does that was taken off, and demands that they are back in
the world within three seconds after they go on.

Usage: returning_check.py <vw_test_network> <vw_keeper> <vw_desk> <vw_server_nexus>
                          <vw_test_player> [seconds to sleep ...]
"""

import getpass
import re
import signal
import sys
import tempfile
import threading
import time
from pathlib import Path

from nexus_check import Program, directory

LONGEST = 3.0


class Player(Program):
    """A player whose lines can be waited for."""

    def __enter__(self):
        super().__enter__()
        self.lines = []
        self.reader = threading.Thread(target=self._read, daemon=True)
        self.reader.start()
        return self

    def _read(self):
        for line in self.process.stdout:
            self.lines.append(line.rstrip())

    def times(self, what):
        return [float(line.split()[0]) for line in list(self.lines) if line.endswith(what)]

    def back_after(self, began, patience=30.0):
        """Seconds from `began` to the next time that they are in the world."""
        while time.time() < began + patience:
            later = [at for at in self.times("In the world") if at > began]
            if later:
                return later[0] - began
            time.sleep(0.02)
        return float("inf")

    def __exit__(self, *_):
        self.process.terminate()
        self.process.wait(timeout=20)


def sleep_and_return(player, seconds, loses_sockets):
    if loses_sockets:
        # They mostly notice it before they stop, and stop on their way back in.
        player.process.send_signal(signal.SIGUSR1)
        time.sleep(0.1)
    player.process.send_signal(signal.SIGSTOP)
    time.sleep(seconds)
    began = time.time()
    player.process.send_signal(signal.SIGCONT)
    return player.back_after(began)


def check(root, programs, sleeps):
    network_program, keeper_program, desk_program, server_program, player_program = programs
    problems = []
    with Program([network_program, directory(root, "network")], "--nexus") as network:
        options = network.output.split()
        socket = str(Path(root) / "keeper.sock")
        me = getpass.getuser()
        keeper = Program([keeper_program, "--data", directory(root, "keeper"), "--socket", socket,
                          "--desk-user", me, "--world-user", me, *options], "Keeping")
        desk = Program([desk_program, "--data", directory(root, "desk"), "--keeper", socket,
                        "--listen", "127.0.0.1", "--port", "0"], "Listening")
        server = Program([server_program, "--data", directory(root, "server"), "--keeper", socket,
                          "--tunnel-port", "0", *options], "Listening")
        with keeper, server, desk:
            port = re.search(r"port (\d+)", desk.output).group(1)
            key = re.search(r"Public key: (\S+)", keeper.output).group(1)
            with Player([player_program, "--data", directory(root, "player"), "--desk",
                         f"127.0.0.1:{port}", "--desk-key", key, *options], "In the world") as player:
                for seconds in sleeps:
                    for loses_sockets in (False, True):
                        # Longer than the time after which a player goes back at once.
                        time.sleep(2)
                        took = sleep_and_return(player, seconds, loses_sockets)
                        name = (f"{seconds:g} s of sleep, sockets "
                                f"{'taken' if loses_sockets else 'kept'}")
                        print(f"{name}: back after {took:.2f} s", flush=True)
                        if took > LONGEST:
                            problems.append(name)
                            print("\n".join(player.lines[-12:]))
                began = time.time()
                player.process.send_signal(signal.SIGUSR1)
                took = player.back_after(began)
                print(f"sockets taken from a player who is awake: back after {took:.2f} s")
                # The silence has to be noticed first.
                if took > 2 * LONGEST:
                    problems.append("a silent connection")
    for problem in problems:
        print(f"FAIL: {problem}")
    return 1 if problems else 0


if __name__ == "__main__":
    with tempfile.TemporaryDirectory() as temporary:
        sys.exit(check(temporary, sys.argv[1:6], [float(s) for s in sys.argv[6:]] or [4.0, 12.0]))
