#!/usr/bin/env python3
"""Looks after the builds and the testers in TestFlight.

  testflight_builds.py status                   builds, groups and how many testers they have
  testflight_builds.py number <system> <least>  a build number that Apple has not seen yet
  testflight_builds.py groups                   makes the groups that are missing
  testflight_builds.py texts                    sends the description and whom Apple may ask
  testflight_builds.py give <system> <build> [group]...
                                                waits for Apple, says what to test and gives
                                                the build to the groups named here
  testflight_builds.py encryption <system> <build>
                                                answers Apple's questions about encryption for
                                                a build that brings its own
  testflight_builds.py open                     opens the public link of "Public" and prints it

A system is ios, macos or visionos. "Owner" has the owner of the account in it. "Internal Team"
is for people who have a role in the account; the owner chooses them in App Store Connect, and
nothing here invites anybody to it. Both get every build at once, without a review.
"NexusVisionWorld" is for people that the owner invites, "Public" for everyone
with the link, which is closed until "open". These two get a build only when "give" names them,
and once Apple's beta review has let it through. Nothing here submits an app to the App Store.

From the environment, and never printed:
  VW_TESTERS          addresses to invite to NexusVisionWorld, with commas between them
  VW_FEEDBACK_EMAIL   where testers can write to
  VW_CONTACT_FIRST_NAME, VW_CONTACT_LAST_NAME, VW_CONTACT_PHONE, VW_CONTACT_EMAIL
                      whom Apple's beta review may ask
See testflight.sh for the key.
"""
import os
import sys
import time
from pathlib import Path

from store_connect import Refusal, StoreConnect

BUNDLE = "com.visionworld.client"
OWNER, TEAM, PRIVATE, PUBLIC = "Owner", "Internal Team", "NexusVisionWorld", "Public"
LANGUAGE = "en-US"
SYSTEMS = {"ios": "IOS", "macos": "MAC_OS", "visionos": "VISION_OS"}
TEXTS = Path(__file__).resolve().parent
# Apple looks at one build of a version at a time, and at six a day.
BUSY = ("ANOTHER_BUILD_IN_REVIEW", "BETA_REVIEW_LIMIT", "RATE_LIMIT", "TOO_MANY")


def text(name):
    return (TEXTS / name).read_text(encoding="utf-8").strip()


class TestFlight:
    def __init__(self):
        self.store = StoreConnect()
        apps = self.store.get(f"/v1/apps?filter[bundleId]={BUNDLE}")["data"]
        exact = [app["id"] for app in apps if app["attributes"]["bundleId"] == BUNDLE]
        if not exact:
            raise SystemExit(f"App Store Connect has no app {BUNDLE}.")
        self.app = {"type": "apps", "id": exact[0]}

    def builds(self):
        """The newest first, as (system, version, number, state, id)."""
        answer = self.store.get(f"/v1/builds?filter[app]={self.app['id']}&sort=-uploadedDate"
                                "&limit=200&include=preReleaseVersion")
        versions = {thing["id"]: thing["attributes"] for thing in answer.get("included", [])}
        for build in answer["data"]:
            version = versions[build["relationships"]["preReleaseVersion"]["data"]["id"]]
            yield (version["platform"], version["version"], build["attributes"]["version"],
                   build["attributes"]["processingState"], build["id"])

    def groups(self):
        answer = self.store.get(f"/v1/betaGroups?filter[app]={self.app['id']}&limit=50")
        return {group["attributes"]["name"]: group for group in answer["data"]}

    def testers(self, group):
        return self.store.get(f"/v1/betaGroups/{group['id']}/betaTesters?limit=200")["data"]

    def status(self):
        for system, version, number, state, build in self.builds():
            detail = self.store.get(f"/v1/builds/{build}/buildBetaDetail")["data"]["attributes"]
            print(f"{system} {version} ({number}): {state}, for the account "
                  f"{detail['internalBuildState']}, for others {detail['externalBuildState']}")
        for name, group in self.groups().items():
            kind = "internal" if group["attributes"]["isInternalGroup"] else "external"
            link = ", with a public link" if group["attributes"].get("publicLinkEnabled") else ""
            print(f"Group {name}: {kind}, {len(self.testers(group))} tester(s){link}")

    def number(self, system, least):
        seen = [int(number.split(".")[0]) for kind, _, number, _, _ in self.builds()
                if kind == SYSTEMS[system]]
        print(max([int(least)] + [number + 1 for number in seen]))

    def add_groups(self):
        groups = self.groups()
        wanted = {OWNER: {"isInternalGroup": True, "hasAccessToAllBuilds": True},
                  TEAM: {"isInternalGroup": True, "hasAccessToAllBuilds": True},
                  PRIVATE: {"isInternalGroup": False, "publicLinkEnabled": False},
                  PUBLIC: {"isInternalGroup": False, "publicLinkEnabled": False}}
        for name, about in wanted.items():
            if name not in groups:
                self.store.post("/v1/betaGroups", "betaGroups", {"name": name, **about}, app=self.app)
        groups = self.groups()
        if not self.testers(groups[OWNER]):
            owner, = self.store.get("/v1/users?filter[roles]=ACCOUNT_HOLDER&limit=2")["data"]
            about = owner["attributes"]
            self.invite(groups[OWNER], about["username"], about["firstName"], about["lastName"])
        there = {person["attributes"]["email"].lower() for person in self.testers(groups[PRIVATE])}
        for address in filter(None, map(str.strip, os.environ.get("VW_TESTERS", "").split(","))):
            if address.lower() not in there:
                self.invite(groups[PRIVATE], address)

    def invite(self, group, address, first=None, last=None):
        about = {"email": address, "firstName": first, "lastName": last}
        self.store.post("/v1/betaTesters", "betaTesters", {k: v for k, v in about.items() if v},
                        betaGroups=[{"type": "betaGroups", "id": group["id"]}])

    def write(self, path, kind, attributes, **owner):
        """Writes a text in our language, whether there is one already or not. `owner` is what
        the text belongs to."""
        (thing,) = owner.values()
        texts = self.store.get(f"/v1/{thing['type']}/{thing['id']}/{path}")["data"]
        mine = [each for each in texts if each["attributes"]["locale"] == LANGUAGE]
        if mine:
            self.store.patch(f"/v1/{path}/{mine[0]['id']}", kind, mine[0]["id"], attributes)
        else:
            self.store.post(f"/v1/{path}", kind, {"locale": LANGUAGE, **attributes}, **owner)

    def send_texts(self):
        missing = [name for name in ("VW_FEEDBACK_EMAIL", "VW_CONTACT_FIRST_NAME",
                                     "VW_CONTACT_LAST_NAME", "VW_CONTACT_PHONE", "VW_CONTACT_EMAIL")
                   if not os.environ.get(name)]
        if missing:
            raise SystemExit("Missing: " + ", ".join(missing))
        self.write("betaAppLocalizations", "betaAppLocalizations",
                   {"description": text("beta_description.txt"),
                    "feedbackEmail": os.environ["VW_FEEDBACK_EMAIL"]}, app=self.app)
        detail = self.store.get(f"/v1/apps/{self.app['id']}/betaAppReviewDetail")["data"]["id"]
        self.store.patch(f"/v1/betaAppReviewDetails/{detail}", "betaAppReviewDetails", detail, {
            "contactFirstName": os.environ["VW_CONTACT_FIRST_NAME"],
            "contactLastName": os.environ["VW_CONTACT_LAST_NAME"],
            "contactPhone": os.environ["VW_CONTACT_PHONE"],
            "contactEmail": os.environ["VW_CONTACT_EMAIL"],
            "demoAccountRequired": False, "notes": text("beta_review_notes.txt")})

    def wait_for(self, system, number):
        for _ in range(90):
            found = [build for build in self.builds()
                     if build[0] == SYSTEMS[system] and build[2] == number]
            if found and found[0][3] != "PROCESSING":
                if found[0][3] != "VALID":
                    raise SystemExit(f"Apple says that the build is {found[0][3]}.")
                return {"type": "builds", "id": found[0][4]}
            time.sleep(30)
        raise SystemExit("Apple is still working on the build. Try again later.")

    def give(self, system, number, *names):
        build = self.wait_for(system, number)
        self.write("betaBuildLocalizations", "betaBuildLocalizations",
                   {"whatsNew": text(f"what_to_test/{system}.txt")}, build=build)
        print(f"Build {number} is ready for the owner and the internal team.")
        groups = self.groups()
        for name in names:
            if name not in groups:
                print(f"There is no group {name} yet, so it is passed over.")
        chosen = [groups[name] for name in names if name in groups]
        if not any(not group["attributes"]["isInternalGroup"] for group in chosen):
            return
        detail = self.store.get(f"/v1/builds/{build['id']}/buildBetaDetail")["data"]["id"]
        self.store.patch(f"/v1/buildBetaDetails/{detail}", "buildBetaDetails", detail,
                         {"autoNotifyEnabled": True})
        for group in chosen:
            if not group["attributes"]["isInternalGroup"]:
                self.store.link(f"/v1/betaGroups/{group['id']}/relationships/builds",
                                build["type"], build["id"])
        try:
            self.store.post("/v1/betaAppReviewSubmissions", "betaAppReviewSubmissions", {},
                            build=build)
        except Refusal as refusal:
            if not any(word in code for code in refusal.codes for word in BUSY):
                raise
            print("Apple is still looking at an earlier build, so the others get a later one.")
            return
        print("The others get it as soon as Apple's beta review lets it through.")

    def sold_in(self, country):
        """Whether the App Store of this country has the app, now or once it is released."""
        availability = self.store.get(f"/v1/apps/{self.app['id']}/appAvailabilityV2")["data"]["id"]
        places = self.store.get(f"/v2/appAvailabilities/{availability}/territoryAvailabilities"
                                "?include=territory&limit=200")
        found = [place["attributes"]["available"] for place in places["data"]
                 if place["relationships"]["territory"]["data"]["id"] == country]
        if len(found) != 1:
            raise SystemExit(f"App Store Connect does not say whether {country} has the app.")
        return found[0]

    def declare_encryption(self, system, number):
        """Outside France, Apple wants no papers for standard algorithms. If it does not call
        us exempt, somebody has to look, so nothing more happens then."""
        if self.sold_in("FRA"):
            raise SystemExit("The app is switched on for France, which wants papers of its own. "
                             "Switch France off at App Store Connect first. Nothing was sent.")
        build = self.wait_for(system, number)
        answers = {"containsProprietaryCryptography": False, "containsThirdPartyCryptography": True,
                   "availableOnFrenchStore": False}
        path = "/v1/appEncryptionDeclarations"
        given = self.store.get(f"{path}?filter[app]={self.app['id']}&limit=50")["data"]
        same = [each for each in given
                if all(each["attributes"].get(key) == value for key, value in answers.items())]
        declaration = same[0] if same else self.store.post(
            path, "appEncryptionDeclarations",
            {"appDescription": text("encryption.txt"), **answers}, app=self.app)["data"]
        about = declaration["attributes"]
        print(f"Apple says: exempt {about.get('exempt')}, "
              f"state {about.get('appEncryptionDeclarationState')}")
        if not about.get("exempt"):
            raise SystemExit("Apple does not call it exempt. Look at App Store Connect, "
                             "App Information, App Encryption Documentation.")
        self.store.link(f"{path}/{declaration['id']}/relationships/builds", build["type"], build["id"])
        print(f"Build {number} has its answers.")

    def open_link(self):
        group = self.groups()[PUBLIC]["id"]
        self.store.patch(f"/v1/betaGroups/{group}", "betaGroups", group, {"publicLinkEnabled": True})
        print(self.groups()[PUBLIC]["attributes"]["publicLink"])


def main():
    command, *rest = sys.argv[1:] or [""]
    steps = {"status": (TestFlight.status, 0), "number": (TestFlight.number, 2),
             "groups": (TestFlight.add_groups, 0), "texts": (TestFlight.send_texts, 0),
             "give": (TestFlight.give, 2), "encryption": (TestFlight.declare_encryption, 2),
             "open": (TestFlight.open_link, 0)}
    step, count = steps.get(command, (None, 0))
    fits = len(rest) == count or (command == "give" and len(rest) > count)
    if step is None or not fits or (count and rest[0] not in SYSTEMS):
        sys.exit(__doc__)
    try:
        step(TestFlight(), *rest)
    except Refusal as refusal:
        sys.exit(str(refusal))


main()
