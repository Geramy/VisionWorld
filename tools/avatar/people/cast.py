"""Who is made: the people of cast.json, and the sets of sets.json in which the same people
wear something else."""
import json
from pathlib import Path

FOLDER = Path(__file__).parent
# What belongs to the clothes of a person, and not to the person.
WORN = ("clothes", "skirts", "flared", "hat", "glasses", "sandals", "buttons", "hems", "sewn", "flaps",
        "even", "hangs", "seat", "chest")


def cast():
    """One record for each, with all that a person wishes for."""
    people = read("cast.json")
    return people + [dressed(person, entry) for entry in read("sets.json") for person in people
                     if person["name"] == entry["person"]]


def read(name):
    return json.loads((FOLDER / name).read_text(encoding="utf-8"))


def dressed(person, entry):
    """A person in other clothes, called such as ada.beach."""
    own = {name: value for name, value in person.items() if name not in WORN}
    own["paints"] = {part: paint for part, paint in person.get("paints", {}).items() if not part.startswith("Clothes")}
    own["paints"] |= entry.get("paints", {})
    return {**own, **{name: value for name, value in entry.items() if name in WORN},
            "name": f"{person['name']}.{entry['set']}"}
