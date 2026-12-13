"""Throwaway PostgreSQL servers for tests: in a container, or from installed programs."""

import os
import re
import secrets
import shutil
import signal
import socket
import subprocess
import tempfile
import time
from pathlib import Path

OLDEST = 16
IMAGE = "postgres:16"
USER = "postgres"
# A single sync can take 40 s on a disk that others fill as fast as they can.
PATIENCE = 300
OWNER = "vision-world.check.owner"
MACHINE = "vision-world.check.machine"


def output_of(*command):
    """What a command printed, or None when it failed or does not exist."""
    try:
        done = subprocess.run(command, capture_output=True, text=True, timeout=60, check=False)
    except (OSError, subprocess.TimeoutExpired):
        return None
    return done.stdout.strip() if done.returncode == 0 else None


def is_alive(process):
    try:
        os.kill(process, 0)
    except ProcessLookupError:
        return False
    except PermissionError:
        pass
    return True


class PostgresServer:
    """Runs until the block ends, and leaves nothing behind."""

    def __init__(self):
        self.password = secrets.token_hex(16)
        with socket.socket() as unused:
            unused.bind(("127.0.0.1", 0))
            self.port = unused.getsockname()[1]

    def address(self, database=USER):
        return (f"host=127.0.0.1 port={self.port} user={USER} password={self.password} "
                f"dbname={database}")

    def make_database(self, name):
        self.psql(f"CREATE DATABASE {name}")

    def wait_until_ready(self):
        """After it was killed, PostgreSQL first syncs each of its 1400 files, and only then
        listens. On a busy disk that takes more than a minute."""
        give_up_at = time.monotonic() + PATIENCE
        while not self.is_ready():
            if not self.is_running() or time.monotonic() > give_up_at:
                raise RuntimeError(f"PostgreSQL did not start. It says:\n{self.last_words()}")
            time.sleep(0.2)


class ContainerServer(PostgresServer):
    name = f"{IMAGE} in a container"

    @staticmethod
    def is_possible():
        return output_of("docker", "image", "inspect", IMAGE) is not None

    @staticmethod
    def remove_abandoned():
        """Those of checks on this machine that were killed before they could clean up."""
        listed = output_of("docker", "ps", "--all",
                           "--filter", f"label={MACHINE}={socket.gethostname()}",
                           "--format", f'{{{{.ID}}}} {{{{.Label "{OWNER}"}}}}') or ""
        for container, owner in map(str.split, listed.splitlines()):
            if not is_alive(int(owner)):
                output_of("docker", "rm", "--force", "--volumes", container)

    def __enter__(self):
        self.remove_abandoned()
        self.container = f"vw-database-check-{os.getpid()}"
        # The password goes through the environment, so that it is in no command line.
        subprocess.run(
            ["docker", "run", "--detach", "--name", self.container,
             "--label", f"{OWNER}={os.getpid()}", "--label", f"{MACHINE}={socket.gethostname()}",
             "--env", "POSTGRES_PASSWORD",
             "--publish", f"127.0.0.1:{self.port}:5432", IMAGE],
            env={**os.environ, "POSTGRES_PASSWORD": self.password},
            stdout=subprocess.DEVNULL, check=True)
        self.wait_until_ready()
        return self

    def __exit__(self, *_):
        self.docker("rm", "--force", "--volumes")

    def docker(self, *command):
        subprocess.run(["docker", *command, self.container], stdout=subprocess.DEVNULL, check=True)

    def is_ready(self):
        # While it sets itself up, it does not listen on the network yet.
        return output_of("docker", "exec", self.container, "pg_isready", "--host", "127.0.0.1",
                         "--username", USER) is not None

    def is_running(self):
        return output_of("docker", "inspect", "--format", "{{.State.Running}}",
                         self.container) == "true"

    def last_words(self):
        # It logs to the standard error stream.
        return subprocess.run(["docker", "logs", "--tail", "20", self.container], text=True,
                              stdout=subprocess.PIPE, stderr=subprocess.STDOUT, check=False).stdout

    def psql(self, sql):
        subprocess.run(["docker", "exec", self.container, "psql", "--quiet", "--username", USER,
                        "--command", sql], check=True)

    def kill(self):
        self.docker("kill")

    def start(self):
        self.docker("start")
        self.wait_until_ready()

    def freeze(self):
        self.docker("pause")

    def thaw(self):
        self.docker("unpause")


class LocalServer(PostgresServer):
    name = "PostgreSQL that is installed here"

    @staticmethod
    def programs():
        """The folder of the newest one that is new enough, or None."""
        found = [Path(path).parent for path in [shutil.which("postgres")] if path]
        found += sorted(Path("/usr/lib/postgresql").glob("*/bin"), reverse=True)
        found += sorted(Path("/opt/homebrew/opt").glob("postgresql@*/bin"), reverse=True)
        for folder in found:
            version = re.search(r" (\d+)", output_of(str(folder / "postgres"), "--version") or "")
            if version and int(version.group(1)) >= OLDEST and (folder / "initdb").exists():
                return folder
        return None

    @staticmethod
    def is_possible():
        # PostgreSQL refuses to run as root.
        return os.geteuid() != 0 and LocalServer.programs() is not None

    def __enter__(self):
        self.folder = Path(tempfile.mkdtemp(prefix="vwdb-", dir="/tmp"))
        secret = self.folder / "password"
        secret.write_text(self.password)
        subprocess.run(
            [self.programs() / "initdb", "--pgdata", self.folder / "data", "--username", USER,
             "--auth", "scram-sha-256", "--pwfile", secret, "--encoding", "UTF8",
             "--no-instructions"],
            stdout=subprocess.DEVNULL, check=True)
        self.process = None
        self.start()
        return self

    def __exit__(self, *_):
        self.kill()
        shutil.rmtree(self.folder)

    def is_ready(self):
        return output_of(str(self.programs() / "pg_isready"), "--host", "127.0.0.1", "--port",
                         str(self.port)) is not None

    def is_running(self):
        return self.process.poll() is None

    def last_words(self):
        log = (self.folder / "log").read_text(encoding="utf-8", errors="replace")
        return "\n".join(log.splitlines()[-20:])

    def psql(self, sql):
        subprocess.run([self.programs() / "psql", "--quiet", "--command", sql],
                       env={**os.environ, "PGHOST": "127.0.0.1", "PGPORT": str(self.port),
                            "PGUSER": USER, "PGPASSWORD": self.password}, check=True)

    def signal_all(self, number):
        children = (output_of("pgrep", "-P", str(self.process.pid)) or "").split()
        for process in [self.process.pid, *map(int, children)]:
            try:
                os.kill(process, number)
            except ProcessLookupError:
                pass

    def kill(self):
        self.signal_all(signal.SIGKILL)
        self.process.wait()

    def start(self):
        with open(self.folder / "log", "a", encoding="utf-8") as log:
            self.process = subprocess.Popen(
                [self.programs() / "postgres", "-D", self.folder / "data", "-p", str(self.port),
                 "-c", "listen_addresses=127.0.0.1", "-c", f"unix_socket_directories={self.folder}"],
                stdout=log, stderr=log)
        self.wait_until_ready()

    def freeze(self):
        self.signal_all(signal.SIGSTOP)

    def thaw(self):
        self.signal_all(signal.SIGCONT)


def possible_server():
    """None when there is no way to run one here."""
    return next((kind() for kind in (ContainerServer, LocalServer) if kind.is_possible()), None)
