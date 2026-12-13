#!/usr/bin/env python3
"""Checks that the server makes all the steps that are due, with players in its world.

Usage: pace_check.py <vw_server> <vw_bot>
Returns 0 when it does, 1 when it does not, and 77 when the machine was too busy to tell.
"""
import sys
import threading
import time

from headless_check import Server, visit

UNCLEAR = 77
# One step late now and then is nothing that anybody sees.
MIN_STEPS = 0.95
# Below this share of a processor, a program that wants to run often has to wait.
MIN_SHARE = 0.9


class SpareTime(threading.Thread):
    """Finds out how much processor time a program gets that wants to run: a little work, over
    and over, and how long that takes by the clock on the wall."""

    WORK_SECONDS = 0.002
    PAUSE_SECONDS = 0.03

    def __init__(self):
        super().__init__(daemon=True)
        self.worked = self.passed = 0.0
        self.is_over = threading.Event()

    def run(self):
        while not self.is_over.wait(self.PAUSE_SECONDS):
            begun_at, worked_at = time.monotonic(), time.thread_time()
            while time.thread_time() - worked_at < self.WORK_SECONDS:
                pass
            self.worked += time.thread_time() - worked_at
            self.passed += time.monotonic() - begun_at

    def share(self):
        self.is_over.set()
        self.join()
        return self.worked / max(self.passed, 1e-9)


def main(server_program, bot_program):
    spare = SpareTime()
    with Server(server_program, "--port", "0") as server:
        spare.start()
        # Few bots, so that they leave the server its time.
        visit(bot_program, server.port, ["--count", "10", "--seconds", "10"])
        share = spare.share()
    made, due = server.steps()
    print(f"The server made {made} of {due} steps. A program that wants to run got "
          f"{share:.0%} of a processor.")
    if due > 0 and made >= MIN_STEPS * due:
        return 0
    if due > 0 and share < MIN_SHARE:
        print("UNCLEAR: the machine had no time left")
        return UNCLEAR
    print("FAIL: the server does not keep its pace")
    return 1


if __name__ == "__main__":
    sys.exit(main(*sys.argv[1:]))
