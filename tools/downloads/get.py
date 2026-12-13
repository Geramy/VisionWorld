#!/usr/bin/env python3
"""Gets large files and programs that are not in the repository.

  get.py <name>...

Names are in downloads.json, each with the SHA-256 that the file must have. Prints the folder
of each, in build/downloads, and downloads nothing that is there already.
"""
import hashlib
import io
import json
import shutil
import sys
import tarfile
import tempfile
import urllib.request
import zipfile
from pathlib import Path

LIST = Path(__file__).with_name("downloads.json")
STORE = Path(__file__).resolve().parents[2] / "build/downloads"


def download(address, checksum):
    if not address.startswith("https://"):
        raise SystemExit(f"{address} is not an https address.")
    with urllib.request.urlopen(address, timeout=60) as answer:
        data = answer.read()
    if hashlib.sha256(data).hexdigest() != checksum:
        raise SystemExit(f"{address} is not the file that {LIST.name} names.")
    return io.BytesIO(data)


def unpack(file, folder):
    if zipfile.is_zipfile(file):
        with zipfile.ZipFile(file) as archive:
            for entry in archive.infolist():
                # Python does not give programs back their right to run.
                Path(archive.extract(entry, folder)).chmod(0o755)
    else:
        file.seek(0)
        with tarfile.open(fileobj=file) as archive:
            # The Python of Xcode is too old for the filter that refuses these.
            for entry in archive:
                path = Path(entry.name)
                if path.is_absolute() or ".." in path.parts or not (entry.isfile() or entry.isdir()):
                    raise SystemExit(f"{entry.name} does not belong into a download.")
            archive.extractall(folder)


def get(name, address, checksum):
    folder = STORE / f"{name}-{checksum[:12]}"
    if not folder.is_dir():
        STORE.mkdir(parents=True, exist_ok=True)
        unfinished = Path(tempfile.mkdtemp(dir=STORE))
        try:
            unpack(download(address, checksum), unfinished)
            unfinished.rename(folder)
        finally:
            shutil.rmtree(unfinished, ignore_errors=True)
    return folder


def main():
    known = json.loads(LIST.read_text(encoding="utf-8"))
    names = sys.argv[1:]
    if not names or not set(names) <= set(known):
        sys.exit(f"{__doc__}\nNames: {', '.join(known)}")
    for name in names:
        print(get(name, known[name]["url"], known[name]["sha256"]))


main()
