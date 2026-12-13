#!/usr/bin/env python3
"""Writes third_party/notices/crates.json: the Rust crates inside the Nexus SDK, with the
texts of their licences.

  collect_crates.py <folder>

Needed when third_party/lemonade-nexus/build.sh builds another commit. Needs git and cargo.
Gets the SDK into the folder, which may be empty. Runs nothing that it downloads.
"""
import json
import re
import subprocess
import sys
from pathlib import Path

ROOT = Path(__file__).resolve().parents[2]
SDK = ROOT / "third_party/lemonade-nexus"
NOTICES = ROOT / "third_party/notices"
TARGETS = ("aarch64-apple-visionos", "aarch64-apple-darwin", "x86_64-unknown-linux-gnu")


def run(*command, folder):
    return subprocess.run(command, cwd=folder, check=True, text=True, capture_output=True).stdout


def get_source(folder, commit, repository):
    folder.mkdir(parents=True, exist_ok=True)
    run("git", "init", "--quiet", ".", folder=folder)
    run("git", "fetch", "--quiet", "--depth", "1", repository, commit, folder=folder)
    run("git", "checkout", "--quiet", "--force", "FETCH_HEAD", folder=folder)


def licence_text(name, crate, licence):
    """Of "MIT OR Apache-2.0" one is enough, and MIT is the short one. "AND" means all.
    What a crate forgot to bring lies in third_party/notices/crates."""
    ours = NOTICES / "crates" / f"{name}.txt"
    if ours.is_file():
        return ours.read_text(encoding="utf-8").strip()
    files = sorted(path for path in crate.iterdir()
                   if re.match(r"(licen[cs]e|copying|unlicense)", path.name, re.IGNORECASE)
                   and path.is_file())
    short = [path for path in files if "mit" in path.name.lower()]
    if "MIT" in licence and " AND " not in licence and short:
        files = short[:1]
    return "\n\n".join(path.read_text(encoding="utf-8").strip() for path in files)


def crates_in(folder):
    """What ends up in the program on any of our systems, without tools of the build."""
    about = json.loads(run("cargo", "metadata", "--locked", "--format-version", "1", folder=folder))
    places = {(each["name"], each["version"]): each for each in about["packages"]}
    for target in TARGETS:
        tree = run("cargo", "tree", "--locked", "--target", target, "--edges",
                   "normal,no-proc-macro", "--prefix", "none", "--format", "{p}", folder=folder)
        for line in tree.splitlines():
            name, version = line.split()[:2]
            crate = places[name, version.removeprefix("v")]
            if crate["source"]:
                yield (name, crate["version"]), crate


def main():
    if len(sys.argv) != 2:
        sys.exit(__doc__)
    build = (SDK / "build.sh").read_text(encoding="utf-8")
    commit = re.search(r"^readonly COMMIT=(\w+)", build, re.MULTILINE)[1]
    repository = re.search(r"https://github\.com/[^}\"]*\.git", build)[0]
    source = Path(sys.argv[1]).resolve()
    get_source(source, commit, repository)
    found = {}
    for part in ("boringtun-ffi", "virtual-netstack"):
        folder = source / "crates" / part
        found.update(crates_in(folder))
    crates = [{"name": name, "version": version, "licence": crate["license"],
               "address": f"https://crates.io/crates/{name}/{version}",
               "text": licence_text(name, Path(crate["manifest_path"]).parent, crate["license"])}
              for (name, version), crate in sorted(found.items())]
    missing = [f"{crate['name']} ({crate['licence']})" for crate in crates if not crate["text"]]
    if missing:
        raise SystemExit("Put the text of the licence into third_party/notices/crates for "
                         + ", ".join(missing))
    (NOTICES / "crates.json").write_text(json.dumps({"commit": commit, "crates": crates}, indent=1,
                                 ensure_ascii=False) + "\n", encoding="utf-8")
    print(f"{len(crates)} crates")


main()
