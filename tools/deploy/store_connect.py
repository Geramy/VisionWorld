#!/usr/bin/env python3
"""Talks to App Store Connect with a key. See testflight.sh for where the key comes from.

  store_connect.py key   where the file with the key is
  store_connect.py id    the name of the key
"""
import base64
import json
import os
import subprocess
import sys
import time
import urllib.error
import urllib.request
from pathlib import Path

HOME = Path.home() / ".appstoreconnect"
ADDRESS = "https://api.appstoreconnect.apple.com"


class Refusal(Exception):
    """What App Store Connect did not want to do, and the codes of its reasons."""

    def __init__(self, text, codes):
        super().__init__(text)
        self.codes = codes


def find_key():
    """The file with the key, and the name that Apple gave the key."""
    name, path = os.environ.get("ASC_KEY_ID"), os.environ.get("ASC_KEY_PATH")
    if path and name:
        return Path(path), name
    keys = [Path(path)] if path else sorted(
        (HOME / "private_keys").glob(f"AuthKey_{name or '*'}.p8"))
    if len(keys) != 1:
        raise SystemExit("There has to be one App Store Connect key, or ASC_KEY_ID says which.")
    return keys[0], keys[0].stem.removeprefix("AuthKey_")


class StoreConnect:
    def __init__(self):
        self._key, self._name = find_key()
        issuer = HOME / "issuer_id"
        self._issuer = os.environ.get("ASC_ISSUER_ID") or (
            issuer.read_text() if issuer.is_file() else "")
        self._issuer = self._issuer.strip()
        if not self._issuer:
            raise SystemExit("ASC_ISSUER_ID is missing. App Store Connect shows it at "
                             "Users and Access > Integrations > App Store Connect API.")

    def get(self, path):
        return self._ask("GET", path)

    def post(self, path, kind, attributes, **relations):
        """`relations` holds the kind and the id of what the new thing belongs to."""
        links = {name: {"data": data} for name, data in relations.items()}
        return self._ask("POST", path, {"data": {
            "type": kind, "attributes": attributes, "relationships": links}})

    def patch(self, path, kind, name, attributes, **relations):
        thing = {"type": kind, "id": name}
        if attributes:
            thing["attributes"] = attributes
        if relations:
            thing["relationships"] = {key: {"data": data} for key, data in relations.items()}
        return self._ask("PATCH", path, {"data": thing})

    def remove(self, path):
        self._ask("DELETE", path)

    @staticmethod
    def send_file(operations, data):
        """Sends a file in the parts that Apple asked for. The addresses are secret too."""
        for part in operations:
            request = urllib.request.Request(
                part["url"], method=part["method"],
                data=data[part["offset"]:part["offset"] + part["length"]],
                headers={h["name"]: h["value"] for h in part["requestHeaders"]})
            for attempt in range(4):
                try:
                    urllib.request.urlopen(request, timeout=300).close()
                    break
                except urllib.error.URLError as error:
                    if attempt == 3:
                        raise SystemExit("A part of the file did not arrive: "
                                         f"{getattr(error, 'code', 'no connection')}") from None
                    time.sleep(5 * (attempt + 1))

    def link(self, path, kind, name):
        """Adds something that exists to something else that exists."""
        self._ask("POST", path, {"data": [{"type": kind, "id": name}]})

    def _ask(self, method, path, body=None):
        request = urllib.request.Request(
            ADDRESS + path, method=method, data=None if body is None else json.dumps(body).encode(),
            headers={"Authorization": f"Bearer {self._pass()}", "Content-Type": "application/json"})
        try:
            with urllib.request.urlopen(request, timeout=60) as answer:
                return json.loads(answer.read() or b"{}")
        except urllib.error.HTTPError as error:
            try:
                reasons = json.loads(error.read())["errors"]
            except (ValueError, KeyError):
                reasons = []
            text = "; ".join(f"{r.get('code')}: {r.get('detail')}" for r in reasons)
            raise Refusal(f"App Store Connect refused {method} {path.split('?')[0]}: "
                          f"{error.code} {text}", [r.get("code", "") for r in reasons]) from None

    def _pass(self):
        """A pass for five minutes, signed with the key."""
        now = int(time.time())
        head = {"alg": "ES256", "kid": self._name, "typ": "JWT"}
        claims = {"iss": self._issuer, "iat": now, "exp": now + 300, "aud": "appstoreconnect-v1"}
        text = ".".join(_encode(json.dumps(part).encode()) for part in (head, claims))
        signature = subprocess.run(["openssl", "dgst", "-sha256", "-sign", str(self._key)],
                                   input=text.encode(), capture_output=True, check=True).stdout
        return f"{text}.{_encode(_plain(signature))}"


def _encode(data):
    return base64.urlsafe_b64encode(data).rstrip(b"=").decode()


def _plain(signature):
    """OpenSSL wraps the two numbers of a signature, the pass wants 32 bytes of each."""
    first = 4 + signature[3]
    numbers = signature[4:first], signature[first + 2:first + 2 + signature[first + 1]]
    return b"".join(number.lstrip(b"\0").rjust(32, b"\0") for number in numbers)


if __name__ == "__main__":
    if sys.argv[1:] not in (["key"], ["id"]):
        sys.exit(__doc__)
    print(find_key()[sys.argv[1] == "id"])
