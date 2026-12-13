#!/usr/bin/env python3
"""Lets each part of the way into the world hang, and demands that a player who does nothing
is inside soon after all parts work again.

A program that is stopped accepts connections and never answers them, as a server does that
is stuck. A player that is stopped is a headset that was taken off.

Usage: stuck_check.py <vw_test_network> <vw_keeper> <vw_desk> <vw_server_nexus>
                      <vw_test_player> [--all] [seconds outside ...]
"""

import signal
import sys
import tempfile
import time

from returning_check import running_world

LONGEST = 15.0
# Longer than a player waits for the next step.
HELD = 12.0
STEPS = ["Looking for the Nexus network", "Logging in to the Nexus network",
         "Joined the Nexus network", "The tunnel is open", "Asking for the group of the world",
         "Asking the desk for an invite", "The desk gave an invite",
         "The network took the invite", "Found the servers of the world",
         "Asking a world server", "A world server answered"]
# Only newcomers get so far, and the desk gives 3 codes a minute to one address.
OF_NEWCOMERS = STEPS[5:8]
BETWEEN_NEWCOMERS = 45.0
PARTS = ["Nexus", "the desk", "the world", "the headset"]
ALL = [(part, step) for step in STEPS for part in PARTS]
MOST_TELLING = [("Nexus", STEPS[1]), ("the headset", STEPS[2]), ("the desk", STEPS[5]),
                ("the world", STEPS[9])]


class Report:
    def __init__(self):
        self.problems = []

    def arrived(self, name, player, began, since=None):
        """`began` is when all parts worked again. Some get in before that, after `since`."""
        lost = max(player.times("Lost"), default=0.0)
        entered = [at for at in player.times("In the world") if at > max(since or began, lost)]
        took = max(0.0, entered[0] - began) if entered else player.back_after(began, 60.0)
        print(f"{'ok  ' if took <= LONGEST else 'LATE'} {name}: inside after {took:.2f} s", flush=True)
        if took > LONGEST:
            self.problems.append(name)
            print("\n".join((player.output.splitlines() + player.lines)[-40:]), flush=True)


def hold(program):
    program.process.send_signal(signal.SIGSTOP)
    time.sleep(HELD)
    program.process.send_signal(signal.SIGCONT)
    return time.time()


def check(root, programs, cases, outside):
    report = Report()
    with running_world(root, programs) as world:
        with world.player("known"):
            pass
        parts = {"Nexus": world.network, "the desk": world.desk, "the world": world.server}
        newcomers = 0
        for part, step in cases:
            name = "known"
            if step in OF_NEWCOMERS:
                newcomers += 1
                name = f"new{newcomers}"
                time.sleep(BETWEEN_NEWCOMERS if newcomers > 1 else 0)
            with world.player(name, step) as player:
                since = time.time()
                if part == "the headset":
                    player.wish("sleep")
                began = hold(parts.get(part, player))
                report.arrived(f'{part} stops at "{step}"', player, began, since)
        time.sleep(BETWEEN_NEWCOMERS if newcomers > 1 else 0)
        with world.player("inside") as player:
            for number in (1, 2):
                player.leave()
                player.wish("hang")
                began = time.time()
                player.wish("enter")
                report.arrived(f"a call of Nexus never returns, round {number}", player, began)
                time.sleep(1)
            for seconds in outside:
                player.leave()
                player.wish("sleep")
                time.sleep(1)
                player.process.send_signal(signal.SIGSTOP)
                time.sleep(seconds)
                player.process.send_signal(signal.SIGCONT)
                began = time.time()
                player.wish("enter")
                report.arrived(f"{seconds:g} s outside", player, began)
                time.sleep(1)
    for problem in report.problems:
        print(f"FAIL: {problem}")
    return 1 if report.problems else 0


if __name__ == "__main__":
    with tempfile.TemporaryDirectory() as temporary:
        wishes = sys.argv[6:]
        wants_all = "--all" in wishes
        times = [float(wish) for wish in wishes if wish != "--all"]
        sys.exit(check(temporary, sys.argv[1:6], ALL if wants_all else MOST_TELLING,
                       times or [5.0]))
