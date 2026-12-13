#!/usr/bin/env python3
"""Stops an app that is not fit for TestFlight.

  check_app.py <VisionWorld.app> [text that must be nowhere in the app]...

It never prints the texts, as they are private.
"""
import json
import plistlib
import re
import subprocess
import sys
from pathlib import Path

REPOSITORY = Path(__file__).resolve().parents[2]
# In so many numbers a short name turns up by chance.
PICTURES = {".car", ".ktx", ".png", ".vwperson"}
PRIVATE_ADDRESS = re.compile(
    rb"(?<![0-9.])(?:10\.[0-9]{1,3}|172\.(?:1[6-9]|2[0-9]|3[01])|192\.168)"
    rb"(?:\.[0-9]{1,3}){2}(?:/[0-9]{1,2})?(?![0-9.])")
TWO_BYTES_A_LETTER = re.compile(rb"(?:[\x20-\x7e]\0){7,}")
# What our own texts give as an example, and the ranges of the tunnel in the Nexus SDK.
HARMLESS = {b"192.168.1.20", b"10.64.0.0/10", b"10.128.0.0/9"}

# Where the page About finds its documents. The name of the account in it is public.
OWN_PAGES = b"https://github.com/Geramy/VisionWorld/"
# Its licence obliges us to show this line.
NEXUS_COPYRIGHT = ("Copyright (c) 2025-2026 Geramy Loveless, Nathan Adams, "
                   "and the Lemonade-Nexus authors")


def read(path):
    """What a file holds, without the two public places above."""
    data = path.read_bytes().replace(OWN_PAGES, b" ")
    if path.name == "Notices.json":
        lines = (line for library in json.loads(data) for text in library.values()
                 for line in text.splitlines())
        data = "\n".join(line for line in lines if line != NEXUS_COPYRIGHT).encode()
    return data


def holds(path, text):
    """Whether a file holds the text as a word, in either of the ways in which apps keep texts."""
    data = read(path)
    around = rb"(?<![A-Za-z0-9])%s(?![A-Za-z0-9])"
    return any(re.search(around % re.escape(text.encode(code)), data)
               for code in ("utf-8", "utf-16-le"))


def private_addresses(data):
    wide = b"\n".join(text.replace(b"\0", b"") for text in TWO_BYTES_A_LETTER.findall(data))
    return set(PRIVATE_ADDRESS.findall(data) + PRIVATE_ADDRESS.findall(wide))


def has_sandbox(app):
    rights = subprocess.run(["codesign", "--display", "--entitlements", "-", "--xml", app],
                            capture_output=True).stdout
    return bool(rights) and plistlib.loads(rights).get("com.apple.security.app-sandbox") is True


def privacy_problems(privacy):
    """The app, the privacy page and the list for App Store Connect have to say the same."""
    kinds = json.loads((REPOSITORY / "tools/deploy/collected.json").read_text())
    told = {kind["NSPrivacyCollectedDataType"].removeprefix("NSPrivacyCollectedDataType")
            for kind in privacy.get("NSPrivacyCollectedDataTypes", [])}
    if told != {kind["type"] for kind in kinds}:
        yield "Its privacy file does not say what tools/deploy/collected.json says."
    page = (REPOSITORY / "docs/Privacy.md").read_text()
    for kind in kinds:
        if f"| {kind['answer']} |" not in page:
            yield f"docs/Privacy.md does not name \"{kind['answer']}\" among what Apple asks for."


def problems(app, private):
    inside = app / "Contents" if (app / "Contents").is_dir() else app
    resources = inside / "Resources" if inside != app else app
    info = plistlib.loads((inside / "Info.plist").read_bytes())
    if not (resources / "Assets.car").is_file() or not (
            info.get("CFBundleIcons") or info.get("CFBundleIconName")):
        yield "It has no icon."
    privacy = resources / "PrivacyInfo.xcprivacy"
    if not privacy.is_file():
        yield "It has no privacy file."
    # With encryption of its own it has the way to the world, whose server keeps names and land.
    elif info.get("ITSAppUsesNonExemptEncryption"):
        yield from privacy_problems(plistlib.loads(privacy.read_bytes()))
    if not (resources / "Notices.json").is_file():
        yield "It has no licences of what others wrote, see cmake/Notices.cmake."
    if not isinstance(info.get("ITSAppUsesNonExemptEncryption"), bool):
        yield "It does not say whether it uses encryption of its own."
    if not info.get("CFBundleDisplayName"):
        yield "It has no name to show under its icon."
    if inside != app and not info.get("LSApplicationCategoryType"):
        yield "It has no category."
    if inside != app and not has_sandbox(app):
        yield "It has no sandbox, which every Mac app in the App Store needs."
    # The name under which the app keeps who the player is on a test server, see TestServer.mm.
    if any(holds(path, "TestServerPerson") for path in app.rglob("*") if path.is_file()):
        yield "It has the field for a test server, which only development builds may have."
    if any(holds(path, "PersonaProbe") for path in app.rglob("*") if path.is_file()):
        yield "It has the test of the Persona video, see VW_PERSONA_TEST."
    if "NSCameraUsageDescription" in info:
        yield "It asks for the camera, which docs/Privacy.md says it does not use."
    if not any(resources.rglob("*.vwperson")):
        yield "It has no people, see VW_PEOPLE_DIR."
    for path in sorted(app.rglob("*")):
        if path.suffix in PICTURES or not path.is_file():
            continue
        if private_addresses(path.read_bytes()) - HARMLESS:
            yield f"{path.relative_to(app)} holds an address of a private network."
        if any(holds(path, text) for text in private):
            yield f"{path.relative_to(app)} holds a private address or name."


def main():
    if len(sys.argv) < 2:
        sys.exit(__doc__)
    app = Path(sys.argv[1])
    found = list(problems(app, [text for text in sys.argv[2:] if text]))
    for problem in found:
        print(f"{app.name}: {problem}", file=sys.stderr)
    sys.exit(1 if found else 0)


main()
