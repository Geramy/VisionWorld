#!/usr/bin/env python3
"""The licences of what others wrote and we ship. third_party/notices has them.

  notices.py check                 stops when something is missing or out of date
  notices.py page                  writes docs/Notices.md
  notices.py app <file> [nexus]    writes what the app shows, also for an app with Nexus
"""
import json
import sys
from pathlib import Path

ROOT = Path(__file__).resolve().parents[2]
NOTICES = ROOT / "third_party/notices"
PAGE = ROOT / "docs/Notices.md"
SDK = "third_party/lemonade-nexus/build.sh"

ABOUT_PAGE = """# What others wrote

The app and the servers contain the work of others. Thank you. These are their
licences. The app shows those that concern it under About. `tools/notices/notices.py page`
writes this page from `third_party/notices`.

The eight people are made from files that their makers gave away without conditions, see
[Sources](avatar/Sources.md). The textures of the ground are our own.

"""


def read(name):
    return (NOTICES / name).read_text(encoding="utf-8")


def libraries():
    return json.loads(read("libraries.json"))


def shipped():
    """Everything, as name, version, licence, address, text and used_in."""
    for library in libraries()["shipped"]:
        yield {**library, "text": read(library["text"]).strip()}
    for crate in json.loads(read("crates.json"))["crates"]:
        yield {**crate, "used_in": "nexus"}


def page():
    everything = list(shipped())
    lines = [ABOUT_PAGE, "| What | Version | Licence | Part of |\n|---|---|---|---|\n"]
    for each in everything:
        part = {"everywhere": "App and servers", "nexus": "The encrypted way to the world",
                "server": "Servers"}[each["used_in"]]
        lines.append(f"| [{each['name']}]({each['address']}) | {each['version']} "
                     f"| {each['licence']} | {part} |\n")
    owners = {}
    for each in everything:
        owners.setdefault(each["text"], []).append(f"{each['name']} {each['version']}")
    for text, names in owners.items():
        lines.append(f"\n<details><summary>{', '.join(names)}</summary>\n\n"
                     f"```text\n{text}\n```\n\n</details>\n")
    return "".join(lines)


def for_the_app(has_nexus):
    parts = ("everywhere", "nexus") if has_nexus else ("everywhere",)
    return [{key: each[key] for key in ("name", "version", "licence", "text")}
            for each in shipped() if each["used_in"] in parts]


def problems():
    known = libraries()
    for library in known["shipped"]:
        source = ROOT / library["pinned_in"]
        if not source.is_file() or library["pin"] not in source.read_text(encoding="utf-8"):
            yield (f"{library['pinned_in']} no longer has {library['name']} {library['version']}. "
                   "Look at its licence and correct third_party/notices/libraries.json.")
    named = {library["pinned_in"] for library in known["shipped"]} | set(known["not_shipped"])
    for path in sorted((ROOT / "cmake").rglob("*.cmake")):
        name = str(path.relative_to(ROOT))
        brings = (path.parent.name == "libraries"
                  or "file(DOWNLOAD" in path.read_text(encoding="utf-8"))
        # The SDK has its own list of what it contains.
        if brings and name not in named and path.name != "nexus.cmake":
            yield f"{name} is not in third_party/notices/libraries.json."
    if json.loads(read("crates.json"))["commit"] not in (ROOT / SDK).read_text(encoding="utf-8"):
        yield f"{SDK} builds another commit. Run tools/notices/collect_crates.py."
    if not PAGE.is_file() or PAGE.read_text(encoding="utf-8") != page():
        yield "docs/Notices.md is out of date. Run tools/notices/notices.py page."


def main():
    command, *rest = sys.argv[1:] or [""]
    if command == "check" and not rest:
        found = list(problems())
        print(*found, sep="\n", end="\n" if found else "")
        sys.exit(1 if found else 0)
    elif command == "page" and not rest:
        PAGE.write_text(page(), encoding="utf-8")
    elif command == "app" and rest and rest[1:] in ([], ["nexus"]):
        Path(rest[0]).write_text(json.dumps(for_the_app(bool(rest[1:])), ensure_ascii=False),
                                 encoding="utf-8")
    else:
        sys.exit(__doc__)


main()
