#!/usr/bin/env python3
"""Plays a real server with real bots whose connections are bad, in real time. All links lead
into the same world at the same time.

Usage: bad_link_check.py <vw_server> <vw_bad_link> <vw_bot>
"""
import io
import sys
import time
from concurrent.futures import ThreadPoolExecutor

from headless_check import Server, visit

# How long the bots stay. The link that breaks does so from second 8 to 10.
VISITS = {"good": 10, "fair": 10, "far": 10, "lossy": 10, "bursty": 10, "breaking": 14}
# Pictures that are lost, or overtaken by a newer one, are gone. How smooth that looks is
# for BadLinkWorldTest, in simulated time.
MIN_UPDATES_PERCENT = "60"


def play(link, server, relay_program, bot_program):
    """Whether the bots on this link were content, and what they said."""
    said = io.StringIO()
    begun_at = time.monotonic()
    with Server(relay_program, "--port", "0", "--server-port", server.port,
                "--link", link) as relay:
        result, _ = visit(bot_program, relay.port, [
            "--count", "10", "--seconds", str(VISITS[link]),
            "--min-updates", MIN_UPDATES_PERCENT], said)
    return result == 0, f"-- {link}, {time.monotonic() - begun_at:.0f} s\n{said.getvalue()}"


def main(server_program, relay_program, bot_program):
    problems = []
    with Server(server_program, "--port", "0") as server, ThreadPoolExecutor(len(VISITS)) as pool:
        visits = {link: pool.submit(play, link, server, relay_program, bot_program)
                  for link in VISITS}
        for link, played in visits.items():
            content, said = played.result()
            print(said, end="", flush=True)
            if not content:
                problems.append(f"the bots were not content on a {link} link")
    for problem in problems:
        print(f"FAIL: {problem}")
    return 1 if problems else 0


if __name__ == "__main__":
    sys.exit(main(*sys.argv[1:]))
