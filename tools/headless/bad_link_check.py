#!/usr/bin/env python3
"""Plays a real server with real bots whose connections are bad, in real time.

Usage: bad_link_check.py <vw_server> <vw_bad_link> <vw_bot>
"""
import sys

from headless_check import Server, visit

# How long the bots stay. The link that breaks does so from second 8 to 10.
VISITS = {"good": 10, "fair": 10, "far": 10, "lossy": 10, "bursty": 10, "breaking": 14}
# How smooth it looks is for BadLinkWorldTest, in simulated time. Here it is enough that
# pictures keep coming: a machine busy with other builds got 17 of 30 a second.
MIN_UPDATES_PERCENT = "40"


def main(server_program, relay_program, bot_program):
    problems = []
    with Server(server_program, "--port", "0") as server:
        for link, seconds in VISITS.items():
            print(f"-- {link}", flush=True)
            with Server(relay_program, "--port", "0", "--server-port", server.port,
                        "--link", link) as relay:
                if visit(bot_program, relay.port, ["--count", "10", "--seconds", str(seconds),
                                                 "--min-updates", MIN_UPDATES_PERCENT]) != 0:
                    problems.append(f"the bots were not content on a {link} link")
    for problem in problems:
        print(f"FAIL: {problem}")
    return 1 if problems else 0


if __name__ == "__main__":
    sys.exit(main(*sys.argv[1:]))
