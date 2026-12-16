#!/usr/bin/env python3
"""Compiles a Loom kernel for the M5 into a library that Metal can load.

compile_kernel.py <loom-compile> <format> <kernel.loom> <library.metallib> [root_symbol]
"""

import subprocess
import sys
import tempfile
from pathlib import Path


def library_in(artifact):
    """The compiler puts a text for its own runtime and a zero byte before the library."""
    start = artifact.find(b"\0MTLB") + 1
    if start == 0:
        raise SystemExit("The compiler wrote no Metal library")
    return artifact[start:]


def main():
    compiler, artifact_format, kernel, library = sys.argv[1:5]
    with tempfile.TemporaryDirectory() as folder:
        artifact = Path(folder, "artifact")
        command = [compiler, f"--format={artifact_format}", "--target=metal:apple10",
                   f"--output={artifact}", kernel]
        if len(sys.argv) > 5:
            command.insert(-1, f"--root=@{sys.argv[5]}")
        if subprocess.run(command).returncode != 0:
            return 1
        Path(library).write_bytes(library_in(artifact.read_bytes()))
    return 0


if __name__ == "__main__":
    sys.exit(main())
