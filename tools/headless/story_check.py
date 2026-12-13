#!/usr/bin/env python3
"""Lets two bots own land, be friends and write to each other on a real server.

Usage: story_check.py <vw_trusting_server> <vw_story> [<folder with vw_database>]

With the folder it also keeps everything in a PostgreSQL that is thrown away afterwards, and
checks that it is all there after the server was stopped and after it was killed.
"""

import os
import subprocess
import sys
import tempfile
from pathlib import Path

from headless_check import Server

ROOT = Path(__file__).resolve().parents[2]
SKIPPED = 77


def without_database():
    return {name: value for name, value in os.environ.items() if not name.startswith("VW_DATABASE")}


def play(story, server, *parts):
    """Stops at the first part that fails, as the others build on it."""
    for part in parts:
        print(f"-- {part}", flush=True)
        done = subprocess.run([story, "--port", server.port, "--part", part], timeout=300, check=False)
        if done.returncode != 0:
            return [f"{part} did not go as it should"]
    return []


def refusal_of(program, environment, *arguments):
    """What the server says when it does not start, or nothing when it does."""
    done = subprocess.run([program, "--port", "0", *arguments], env=environment, timeout=60,
                          capture_output=True, text=True, check=False)
    return done.stderr if done.returncode == 2 else ""


def in_memory(program, story):
    with Server(program, "--port", "0", environment=without_database()) as server:
        problems = play(story, server, "build", "talk", "report", "verify", "furnish",
                        "verify-things", "import", "verify-models", "befriend", "verify-friends", "write", "read",
                        "read-nothing", "give", "take", "part", "verify-parted", "talk-parted",
                        "write-parted", "remove", "verify-removed")
    if "NO DATABASE" not in server.output:
        problems.append("the server did not say that it forgets the land")

    print("-- a database that is not there", flush=True)
    nowhere = {**without_database(), "VW_DATABASE": "host=/nowhere"}
    if "Cannot load" not in refusal_of(program, nowhere):
        problems.append("the server started without the database that it was told to use")

    print("-- places for a server that believes everyone", flush=True)
    anywhere = ["--unencrypted-test", "yes", "--listen"]
    if "home network" not in refusal_of(program, without_database(), *anywhere, "0.0.0.0"):
        problems.append("the server that believes everyone let the world in")
    if "uses a database only" not in refusal_of(program, nowhere, *anywhere, "10.1.2.3"):
        problems.append("the server that believes everyone let the network change stored land")
    return problems


def reports(tools, environment):
    """What those who run the world read."""
    return subprocess.run([Path(tools) / "vw_database", "reports"], env=environment, check=True,
                          capture_output=True, text=True).stdout


def in_database(program, story, tools):
    sys.path.insert(0, str(ROOT / "tools/database"))
    from postgres_servers import possible_server  # pylint: disable=import-outside-toplevel

    postgres = possible_server()
    if postgres is None:
        return None
    with tempfile.TemporaryDirectory() as notes, postgres:
        postgres.make_database("world")
        address = Path(notes) / "address"
        address.touch(mode=0o600)
        address.write_text(postgres.address("world"))
        environment = {**without_database(), "VW_DATABASE_FILE": str(address),
                       "VW_FILES_DIRECTORY": str(Path(notes) / "files"),
                       "VW_FILES_KEEP_FREE_GB": "0"}
        subprocess.run([Path(tools) / "vw_database", "update", ROOT / "projects/VWStorage/migrations"],
                       env=environment, check=True)

        with Server(program, "--port", "0", environment=environment) as server:
            problems = play(story, server, "build", "verify", "furnish", "import", "befriend",
                            "verify-friends", "write", "give", "report")
        if "Go away!" not in reports(tools, environment):
            problems.append("a report is not in the database")
        print("-- after the server was stopped", flush=True)
        with Server(program, "--port", "0", environment=environment) as server:
            problems += play(story, server, "verify", "verify-things", "verify-models", "verify-friends", "read",
                             "verify-given", "take", "part")
            server.process.kill()
        print("-- after the server was killed", flush=True)
        with Server(program, "--port", "0", environment=environment) as server:
            problems += play(story, server, "verify", "verify-things", "verify-models", "verify-parted",
                             "talk-parted", "read-nothing", "write-parted", "remove",
                             "verify-removed")
        print("-- after Ann was removed", flush=True)
        with Server(program, "--port", "0", environment=environment) as server:
            problems += play(story, server, "verify-removed")
        if "Go away!" in reports(tools, environment):
            problems.append("what Ann reported is still there")
        if postgres.password in server.output:
            problems.append("the server printed the password")
    return problems


def main(program, story, tools=None):
    problems = in_memory(program, story) if tools is None else in_database(program, story, tools)
    if problems is None:
        print("Skipped: there is no PostgreSQL to start")
        return SKIPPED
    for problem in problems:
        print(f"FAIL: {problem}")
    return 1 if problems else 0


if __name__ == "__main__":
    sys.exit(main(*sys.argv[1:4]))
