#!/usr/bin/env python3
"""Fills the page of the app in the App Store. Never submits it, and never touches a price.

  store_page.py save <folder>             writes down all that is on the page now
  store_page.py texts <folder>            sends the texts, see below
  store_page.py media <system> <folder>   replaces pictures and films of a system, in the order
                                          of their names: films .mp4 or .mov, pictures .png or .jpg
  store_page.py art <folder>              replaces header.png and search.png, which iOS 27 shows
  store_page.py look <folder>             fetches all pictures as Apple processed them

Texts lie in files: subtitle, privacy_url, description, promotional, keywords, support_url,
marketing_url, review_notes, copyright, release (MANUAL or AFTER_APPROVAL), each with .txt. A
file that is not there changes nothing. "ios/description.txt" counts for that system alone,
which is ios, macos or visionos.
category.txt holds the first category with its kinds, and in a second line the second one:
"GAMES GAMES_SIMULATION GAMES_ADVENTURE" and "SOCIAL_NETWORKING".
The review notes go with the contact for App Review, which is in no file of the repository:
VW_CONTACT_FIRST_NAME, VW_CONTACT_LAST_NAME, VW_CONTACT_PHONE, VW_CONTACT_EMAIL, as for
testflight_builds.py. "save" leaves it out. See testflight.sh for the key.
"""
import json
import os
import sys
import time
import urllib.request
from pathlib import Path

from store_connect import Refusal, StoreConnect

BUNDLE, LANGUAGE = "com.visionworld.client", "en-US"
SYSTEMS = {"ios": "IOS", "macos": "MAC_OS", "visionos": "VISION_OS"}
# The largest display of each, which Apple scales down for the others. A folder for iPhone or
# iPad belongs to the version for iOS.
DISPLAYS = {"visionos": "VISION_PRO_PROFILE", "macos": "MAC_PROFILE",
            "iphone": "IPHONE_DYNAMIC_ISLAND_LARGE_PROFILE", "ipad": "IPAD_13_PROFILE"}
FILMS, PICTURES = (".mp4", ".mov"), (".png", ".jpg")
OF_THE_APP = {"subtitle": "subtitle", "privacy_url": "privacyPolicyUrl"}
OF_A_VERSION = {"description": "description", "promotional": "promotionalText", "keywords": "keywords",
                "support_url": "supportUrl", "marketing_url": "marketingUrl"}
OF_A_RELEASE = {"copyright": "copyright", "release": "releaseType"}
CONTACT = {"VW_CONTACT_FIRST_NAME": "contactFirstName", "VW_CONTACT_LAST_NAME": "contactLastName",
           "VW_CONTACT_PHONE": "contactPhone", "VW_CONTACT_EMAIL": "contactEmail"}
CATEGORIES = ("primaryCategory", "primarySubcategoryOne", "primarySubcategoryTwo", "secondaryCategory")
EDITABLE = ("PREPARE_FOR_SUBMISSION", "METADATA_REJECTED", "REJECTED", "DEVELOPER_REJECTED", "INVALID_BINARY")


class StorePage:
    def __init__(self):
        self.store = StoreConnect()
        apps = self.store.get(f"/v1/apps?filter[bundleId]={BUNDLE}")["data"]
        self.app = next(app["id"] for app in apps if app["attributes"]["bundleId"] == BUNDLE)
        self.library = self.store.get(f"/v1/apps/{self.app}/assetLibrary")["data"]["id"]

    def _english(self, path):
        return next(text for text in self.store.get(path)["data"] if text["attributes"]["locale"] == LANGUAGE)

    def about(self):
        """What all systems share: the names, the address of the privacy page and the categories."""
        info = next(info for info in self.store.get(f"/v1/apps/{self.app}/appInfos")["data"]
                    if info["attributes"]["state"] in EDITABLE)
        return info["id"]

    def names(self):
        return self._english(f"/v1/appInfos/{self.about()}/appInfoLocalizations")

    def categories(self):
        info = self.store.get(f"/v1/appInfos/{self.about()}?include=" + ",".join(CATEGORIES))
        links = info["data"]["relationships"]
        return {key: (links[key].get("data") or {}).get("id") for key in CATEGORIES}

    def send_categories(self, text):
        first, *second = (line.split() for line in text.splitlines() if line.strip())
        chosen = dict(zip(CATEGORIES, [*(first + [None] * 3)[:3], *(second[0] if second else [])]))
        self.store.patch(f"/v1/appInfos/{self.about()}", "appInfos", self.about(), None,
                         **{key: name and {"type": "appCategories", "id": name} for key, name in chosen.items()})

    def version(self, system):
        found = self.store.get(f"/v1/apps/{self.app}/appStoreVersions?filter[platform]={SYSTEMS[system]}")
        return next(v for v in found["data"] if v["attributes"]["appVersionState"] in EDITABLE)

    def words(self, system):
        return self._english(f"/v1/appStoreVersions/{self.version(system)['id']}/appStoreVersionLocalizations")

    def placements(self, system):
        words = self.words(system)["id"]
        return self.store.get(f"/v1/appStoreVersionLocalizations/{words}/placements"
                              "?include=image,video&limit=200")

    def save(self, folder):
        kept = {"about": self.names()["attributes"], "categories": self.categories(), "images": self._library("images"),
                "videos": self._library("videos")}
        for system in SYSTEMS:
            version = self.version(system)
            kept[system] = {"version": version["attributes"], "words": self.words(system)["attributes"],
                            "review": self._without_contact(version["id"]), "placements": self.placements(system)}
        folder.mkdir(parents=True, exist_ok=True)
        (folder / "page.json").write_text(json.dumps(kept, indent=1, ensure_ascii=False))

    def _library(self, kind):
        return self.store.get(f"/v1/appAssetLibraries/{self.library}/{kind}?limit=200")["data"]

    def _review(self, version):
        return self.store.get(f"/v1/appStoreVersions/{version}/appStoreReviewDetail").get("data")

    def _without_contact(self, version):
        if known := self._review(version):
            about = known["attributes"]
            for field in CONTACT.values():
                about[field] = "given" if about[field] else None
        return known

    def send_texts(self, folder):
        def read(system, names):
            for name, field in names.items():
                for path in (folder / system / f"{name}.txt", folder / f"{name}.txt"):
                    if path.is_file():
                        yield field, path.read_text(encoding="utf-8").strip()
                        break

        shared = dict(read("", OF_THE_APP))
        if shared:
            text = self.names()
            self.store.patch(f"/v1/appInfoLocalizations/{text['id']}", text["type"], text["id"], shared)
        if (category := folder / "category.txt").is_file():
            self.send_categories(category.read_text(encoding="utf-8"))
        for system in SYSTEMS:
            version, words = self.version(system), self.words(system)
            if new := dict(read(system, OF_A_VERSION)):
                self.store.patch(f"/v1/appStoreVersionLocalizations/{words['id']}", words["type"], words["id"], new)
            if owner := dict(read(system, OF_A_RELEASE)):
                self.store.patch(f"/v1/appStoreVersions/{version['id']}", version["type"], version["id"], owner)
            if notes := dict(read(system, {"review_notes": "notes"})):
                self._send_notes(version, notes)
            print(f"{system}: sent")

    def _send_notes(self, version, notes):
        notes["demoAccountRequired"] = False
        notes |= {field: os.environ[name] for name, field in CONTACT.items() if os.environ.get(name)}
        if known := self._review(version["id"]):
            if not (known["attributes"]["contactEmail"] or "contactEmail" in notes):
                print("The notes stay as they are: Apple changes them only with a contact for App Review.")
                return
            self.store.patch(f"/v1/appStoreReviewDetails/{known['id']}", known["type"], known["id"], notes)
        else:
            self.store.post("/v1/appStoreReviewDetails", "appStoreReviewDetails", notes,
                            appStoreVersion={"type": "appStoreVersions", "id": version["id"]})

    def _upload(self, path, category):
        """Gives the reference to the file once Apple has processed it."""
        is_film = path.suffix in FILMS
        kind = "appAssetLibraryVideos" if is_film else "appAssetLibraryImages"
        data = path.read_bytes()
        about = {"fileName": path.name, "fileSize": len(data), "category": category, "referenceName": path.stem}
        if is_film:
            about["previewFrameTimeCode"] = "00:00:05:00"
        asset = self.store.post(f"/v1/{kind}", kind, about,
                                assetLibrary={"type": "appAssetLibraries", "id": self.library})["data"]
        self.store.send_file(asset["attributes"]["uploadOperations"], data)
        where = f"/v1/{kind}/{asset['id']}"
        self.store.patch(where, kind, asset["id"], {"uploaded": True})
        for _ in range(180):
            state = self.store.get(where)["data"]["attributes"]
            if state["state"] == "FAILED":
                self.store.remove(where)
                raise SystemExit(f"Apple does not take {path.name}: {state.get('stateDetails')}")
            if state["state"] not in ("AWAITING_UPLOAD", "UPLOAD_COMPLETE"):
                print(f"{path.name}: {state['state']}")
                return {"type": kind, "id": asset["id"]}
            time.sleep(10)
        raise SystemExit(f"Apple still works on {path.name}. Look at the page later.")

    def _place(self, system, what, group, asset):
        relation = "video" if asset["type"].endswith("Videos") else "image"
        return self.store.post(
            "/v1/appAssetLibraryPlacements", "appAssetLibraryPlacements",
            {"placementType": what, "placementGroup": group},
            appStoreVersionLocalization={"type": "appStoreVersionLocalizations", "id": self.words(system)["id"]},
            **{relation: asset})["data"]["id"]

    def _replace(self, system, what, group, files, category):
        """Everything new is uploaded before anything old is taken off the page."""
        new = [self._upload(path, category) for path in files]
        for old in self.placements(system)["data"]:
            about = old["attributes"]
            if (about["placementType"], about["placementGroup"]) == (what, group):
                self.store.remove(f"/v1/appAssetLibraryPlacements/{old['id']}")
        placed = [self._place(system, what, group, asset) for asset in new]
        kind = "appAssetLibraryPlacementOrderingRequests"
        if len(placed) > 1:
            self.store.post(f"/v1/{kind}", kind, {"placementGroup": group},
                            orderedPlacements=[{"type": "appAssetLibraryPlacements", "id": i} for i in placed],
                            appStoreVersionLocalization={"type": "appStoreVersionLocalizations",
                                                         "id": self.words(system)["id"]})

    def send_media(self, display, folder):
        system = "ios" if display in ("iphone", "ipad") else display
        files = sorted(folder.iterdir())
        for what, kinds in (("APP_PREVIEW", FILMS), ("APP_SCREENSHOT", PICTURES)):
            if chosen := [path for path in files if path.suffix in kinds]:
                self._replace(system, what, DISPLAYS[display], chosen, "APP_SCREENSHOTS_AND_PREVIEWS")

    def send_art(self, folder):
        for name, what in (("header", "PRODUCT_PAGE_HEADER_ASSET"), ("search", "APP_STORE_SEARCH_RESULTS_ASSET")):
            if (path := folder / f"{name}.png").is_file():
                self._replace("ios", what, "DEFAULT_PROFILE", [path], "CREATIVE_ASSETS")

    def look(self, folder):
        folder.mkdir(parents=True, exist_ok=True)
        for system in SYSTEMS:
            answer = self.placements(system)
            assets = {thing["id"]: thing["attributes"] for thing in answer.get("included", [])}
            for number, placed in enumerate(answer["data"], 1):
                links = placed["relationships"]
                asset = next((assets[links[kind]["data"]["id"]] for kind in ("image", "video")
                              if links.get(kind, {}).get("data")), {})
                about = placed["attributes"]
                print(system, about["placementType"], about["placementGroup"], about["state"], asset.get("fileName"))
                picture = asset.get("imageAsset") or (asset.get("previewFrameImage") or {}).get("image")
                if picture:
                    address = (picture["templateUrl"].replace("{w}", str(picture["width"]))
                               .replace("{h}", str(picture["height"])).replace("{f}", "jpg"))
                    name = f"{system}-{number:02}-{Path(asset['fileName']).stem}.jpg"
                    with urllib.request.urlopen(address, timeout=120) as bytes_sent:
                        (folder / name).write_bytes(bytes_sent.read())


def main(wanted):
    match wanted:
        case ["save", folder]:
            StorePage().save(Path(folder))
        case ["texts", folder]:
            StorePage().send_texts(Path(folder))
        case ["media", display, folder] if display in DISPLAYS:
            StorePage().send_media(display, Path(folder))
        case ["art", folder]:
            StorePage().send_art(Path(folder))
        case ["look", folder]:
            StorePage().look(Path(folder))
        case _:
            sys.exit(__doc__)


if __name__ == "__main__":
    try:
        main(sys.argv[1:])
    except Refusal as problem:
        sys.exit(str(problem))
