#!/usr/bin/env python3
"""Tests storage against a real PostgreSQL that is thrown away afterwards.

Usage: database_check.py <folder with VWStorageTests, vw_database and vw_storage_trial>
           [--gone <seconds>] [--cities <count>] [--parcels <count in each city>]
           [--things <count in each city>]
"""

import argparse
import os
import signal
import subprocess
import sys
import tempfile
import time
from pathlib import Path

from postgres_servers import IMAGE, OLDEST, PATIENCE, possible_server

SKIPPED = 77
MIGRATIONS = Path(__file__).resolve().parents[2] / "projects/VWStorage/migrations"


class Check:
    def __init__(self, server, programs, notes):
        self.server = server
        self.programs = programs
        self.notes = notes
        self.promises = notes / "promises"
        self.promises.touch()
        self.worlds = []

    def __enter__(self):
        return self

    def __exit__(self, *_):
        """A world that goes on after a failed check would never end."""
        for world in self.worlds:
            world.kill()
            world.wait()

    def environment(self, database):
        """The address is in a file that only we can read."""
        file = self.notes / f"address-{database}"
        file.touch(mode=0o600)
        file.write_text(self.server.address(database))
        return {**os.environ, "VW_DATABASE_FILE": str(file)}

    def run(self, program, *arguments, database="storm", **more):
        return subprocess.run([self.programs / program, *arguments],
                              env=self.environment(database), check=True, **more)

    def make_tables(self, database):
        self.server.make_database(database)
        self.run("vw_database", "update", MIGRATIONS, database=database)

    def unit_tests(self):
        environment = {**os.environ, "VW_TEST_DATABASE": self.server.address()}
        subprocess.run([self.programs / "VWStorageTests", "--gtest_brief=1"], env=environment,
                       check=True)

    def wait_for_disk(self, wanted):
        self.server.psql(f"ALTER SYSTEM SET fsync = {'on' if wanted else 'off'}")
        self.server.psql("SELECT pg_reload_conf()")

    def storm(self):
        """A world that makes cities and things as fast as it can, and writes down each stored one."""
        with open(self.promises, "a", encoding="utf-8") as promises:
            world = subprocess.Popen([self.programs / "vw_storage_trial", "storm", "1000000"],
                                     stdout=promises, env=self.environment("storm"))
        self.worlds.append(world)
        return world

    def wait_for_promises(self, count):
        wanted = count + (stored := len(self.promises.read_text().splitlines()))
        give_up_at = time.monotonic() + PATIENCE
        while stored < wanted:
            before, stored = stored, len(self.promises.read_text().splitlines())
            if stored > before:
                give_up_at = time.monotonic() + PATIENCE
            elif time.monotonic() > give_up_at:
                raise RuntimeError("nothing more is stored")
            time.sleep(0.02)

    def verify(self):
        with open(self.promises, encoding="utf-8") as promises:
            self.run("vw_storage_trial", "verify", stdin=promises)

    def stop(self, world):
        world.send_signal(signal.SIGTERM)
        if world.wait(timeout=120) != 0:
            raise RuntimeError("the world did not stop well")

    def outage(self, name, begin, end, seconds):
        print(f"-- the database {name} for {seconds:g} s", flush=True)
        world = self.storm()
        self.wait_for_promises(20)
        begin()
        time.sleep(seconds)
        if world.poll() is not None:
            raise RuntimeError("the world did not live through it")
        end()
        back = time.monotonic()
        self.wait_for_promises(20)
        print(f"Changes were stored again {time.monotonic() - back:.1f} s later", flush=True)
        self.stop(world)
        self.verify()


def check(this, options):
    print("-- update the tables, twice", flush=True)
    this.make_tables("storm")
    this.run("vw_database", "update", MIGRATIONS)

    print("-- unit tests", flush=True)
    # Each test drops its database, and then PostgreSQL syncs all that is new, 370 files at
    # the first time. On a busy machine that takes longer than a statement may.
    # LostAnswerTest breaks only the connection; whatever kills the database or the world
    # comes after this and waits for the disk.
    this.wait_for_disk(False)
    this.unit_tests()
    this.wait_for_disk(True)

    for attempt in range(5):
        print(f"-- kill the world while it writes, {attempt + 1} of 5", flush=True)
        world = this.storm()
        this.wait_for_promises(10 + 7 * attempt)
        world.kill()
        world.wait()
        this.verify()

    this.outage("is killed and gone", this.server.kill, this.server.start, options.gone)
    this.outage("is frozen", this.server.freeze, this.server.thaw, options.gone)

    print("-- loading", flush=True)
    this.make_tables("loading")
    this.run("vw_storage_trial", "measure", str(options.cities), str(options.parcels),
             str(options.things), database="loading")


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("programs", type=lambda path: Path(path).resolve())
    parser.add_argument("--gone", type=float, default=3.0)
    parser.add_argument("--cities", type=int, default=100)
    parser.add_argument("--parcels", type=int, default=4)
    parser.add_argument("--things", type=int, default=20)
    options = parser.parse_args()

    server = possible_server()
    if server is None:
        print(f"Skipped: needs Docker with the image {IMAGE} (docker pull {IMAGE}), or an "
              f"installed PostgreSQL {OLDEST} or newer and a user other than root")
        return SKIPPED
    print(f"Using {server.name}", flush=True)
    with tempfile.TemporaryDirectory() as notes, server:
        with Check(server, options.programs, Path(notes)) as this:
            check(this, options)
    print("All is well")
    return 0


if __name__ == "__main__":
    sys.exit(main())
