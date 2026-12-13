#!/usr/bin/env python3
"""Fails when the list of shaders in vw_frame_times lacks one of the app. Then its file is missing in `shaders` in
projects/VWFrameTimes/CMakeLists.txt."""

import re
import subprocess
import sys
from pathlib import Path

from shader_table import Run

PLAIN = re.compile(r"^(?:vertex|fragment|kernel)\s+\w+\s+(\w+)\s*\(", re.MULTILINE)
# Some are made from a template and get their names one by one.
NAMED = re.compile(r'host_name\("(\w+)"\)')
TEMPLATE = re.compile(r"^template <[^>]*>\s*(?:vertex|fragment|kernel)\s+\w+\s+(\w+)\s*\(", re.MULTILINE)


def shaders_in(text):
    return (set(PLAIN.findall(text)) | set(NAMED.findall(text))) - (set(TEMPLATE.findall(text)) - set(NAMED.findall(text)))


def main():
    program, sources = sys.argv[1:]
    done = subprocess.run([program, "-EachShader", "YES", "-Counts", "YES"], capture_output=True, text=True, check=True)
    listed = Run.read(done.stdout).counts.keys()
    missing = {name: file.name for file in sorted(Path(sources).rglob("*.metal"))
               for name in shaders_in(file.read_text()) if name not in listed}
    for name, file in missing.items():
        print(f"{name} of {file} is not measured: see tools/performance/every_shader.py")
    print(f"{len(listed)} shaders are measured")
    return 1 if missing else 0


if __name__ == "__main__":
    sys.exit(main())
