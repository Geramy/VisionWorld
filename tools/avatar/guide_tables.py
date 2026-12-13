#!/usr/bin/env python3
"""Fills the tables of docs/avatar from skeleton.json:
  python3 tools/avatar/guide_tables.py [--check]
A table stands between <!-- table: name --> and <!-- end -->. With --check nothing is
written, and the script ends with 1 if a page is out of date.
"""
import json
import re
import sys
from pathlib import Path

sys.path.insert(0, str(Path(__file__).parent))

from checking.messages import MESSAGES  # noqa: E402
from definition import Definition  # noqa: E402

ROOT = Path(__file__).resolve().parents[2]
GUIDES = ROOT / "docs/avatar"
PEOPLE = Path(__file__).with_name("people")
MARKED = re.compile(r"(<!-- table: ([a-z-]+) -->\n).*?(<!-- end -->)", re.DOTALL)
SOURCES = {"head": "tracked", "hand": "tracked while seen", "estimated": "estimated"}
AXES = {(1, 0, 0): "+x", (-1, 0, 0): "-x", (0, 1, 0): "+y", (0, -1, 0): "-y", (0, 0, 1): "+z", (0, 0, -1): "-z"}


def table(head, rows):
    lines = [head, ["---"] * len(head), *rows]
    return "".join("| " + " | ".join(str(cell).replace("|", "\\|") for cell in line) + " |\n" for line in lines)


def code(names):
    return ", ".join(f"`{name}`" for name in names)


def place(position):
    return " ".join(f"{value:.4f}" for value in position)


def axis(direction):
    return AXES.get(tuple(round(value, 3) for value in direction)) or " ".join(f"{value:.2f}" for value in direction)


def yes(value):
    return "yes" if value else ""


class Tables:
    def __init__(self, definition):
        self.d = definition

    def parts(self):
        return table(["Part", "Where it comes from", "Note"],
                     [[part["title"], SOURCES[part["source"]], part["note"]] for part in self.d["parts"]])

    def bones(self):
        return table(["Bone", "Parent", "Place in the rest pose (x y z)", "Needed", "VRM 1.0", "Mixamo"],
                     [[f"`{bone['name']}`", f"`{bone['parent']}`" if bone["parent"] else "", place(bone["position"]),
                       yes(bone["required"]), yes(bone["vrm"]), bone["mixamo"] or ""] for bone in self.d["bones"]])

    def hands(self):
        return table(["ARKit joint", "Bone, left hand"],
                     [[f"`{bone['arkit']}`", f"`{bone['name']}`"] for bone in self.d["bones"]
                      if bone["arkit"] and bone["name"].startswith("left")])

    def limits(self):
        limits = self.d["limits"]
        low, high = limits["length"]
        return table(["What", "Allowed"], [
            ["Height of the body", "{} to {} m".format(*limits["height"])],
            ["Length of each part", f"{low:.0%} to {high:.0%} of the template"],
            ["Direction of a bone", f"up to {limits['direction_degrees']} degrees from the template"],
            ["Lowest point", f"within {limits['floor'] * 100:.0f} cm of the ground"],
            ["Points of the neck ring", f"within {limits['seam'] * 1000:.1f} mm"],
            ["Attachment points", f"within {limits['point_distance'] * 100:.0f} cm of their place on the body"]])

    def levels(self):
        rows = [[level["name"], f"`Head{level['suffix']}`, `Body{level['suffix']}`",
                 f"up to {level['up_to_metres']} m" if level["up_to_metres"] else "further",
                 f"{level['triangles']:,}", f"{level['texture']} x {level['texture']}" if level["texture"] else "none, colors of the points",
                 level["bones"], level["shapes"]] for level in self.d["budgets"]["levels"]]
        return table(["Version", "Mesh names", "Used", "Triangles, all meshes together", "Largest picture", "Bones", "Face shapes"], rows)

    def level_names(self):
        return "".join(f"- **{level['name']}**, {kind}: {code(level[key])}\n" for level in self.d["budgets"]["levels"]
                       for key, kind in (("boneNames", "bones"), ("shapeNames", "face shapes")) if level[key])

    def budgets(self):
        budgets = self.d["budgets"]
        return table(["What", "At most"], [["Bones that move one point", budgets["bones_per_point"]],
                                           ["Size of the .glb file", f"{budgets['file_megabytes']} MB"]])

    def shapes(self, *regions):
        return table(["Name", "What it does", "In the template"],
                     [[f"`{shape['name']}`", shape["does"],
                       (("rough. " if shape["rough"] else "") + shape.get("note", "")).strip() or "good"]
                      for shape in self.d["faceShapes"] if shape["region"] in regions])

    def shapes_eyes(self):
        return self.shapes("eyes")

    def shapes_brows(self):
        return self.shapes("brows", "cheeks", "nose")

    def shapes_jaw(self):
        return self.shapes("jaw", "tongue")

    def shapes_mouth(self):
        return self.shapes("mouth")

    def drives(self):
        return table(["Face shape", "Bone", "Turn", "Move (mm)"],
                     [[f"`{drive['shape']}`", f"`{drive['bone']}`",
                       f"{drive['degrees']} degrees around {axis(drive['turn'])}" if drive["degrees"] else "",
                       " ".join(f"{value * 1000:.1f}" for value in drive["move"]) if any(drive["move"]) else ""]
                      for drive in self.d["drives"]])

    def points(self):
        return table(["Point", "Bone", "Place (x y z)", "Forward", "Up", "Server", "For"],
                     [[f"`{point['name']}`", f"`{point['parent']}`", place(point["position"]), axis(point["forward"]),
                       axis(point["up"]), yes(point["server"]), point["use"]] for point in self.d["points"]])

    def object_points(self):
        return table(["On the object", "Meets on the body", "For"],
                     [[f"`{point['name']}`", "any point" if point["meets"] == ["*"] else code(point["meets"]), point["use"]]
                      for point in self.d["objectPoints"]])

    def sliders(self):
        makehuman = json.loads((PEOPLE / "sliders.json").read_text(encoding="utf-8"))

        def made(name):
            found = makehuman.get(name)
            if not found:
                return "length of bones only"
            macro = [f"`{found['macro']}`, {found['from']} to {found['to']}"] if "macro" in found else []
            forms = [code(form.split("/")[1] for form in found["high"])] if "high" in found else []
            return ", ".join(macro + forms)
        return table(["Slider", "From", "To", "What it does", "MakeHuman form at the high end"],
                     [[f"`{slider['name']}`", slider["low"], slider["high"], slider["does"], made(slider["name"])]
                      for slider in self.d["sliders"]])

    def look_slots(self):
        return table(["Place", "For"], [[f"`{slot['name']}`", slot["use"]] for slot in self.d["lookSlots"]])

    def messages(self):
        return table(["Kind", "Message", "What to do"],
                     [[kind, re.sub(r"\{[^}]*\}", "...", text).replace("......", "..."), remedy]
                      for kind, text, remedy in sorted(MESSAGES.values(), key=lambda message: message[0] != "Problem")])


def filled(text, tables):
    return MARKED.sub(lambda found: found[1] + "\n" + getattr(tables, found[2].replace("-", "_"))() + "\n" + found[3], text)


def missing_pieces():
    """Pieces of the eight people that Sources.md does not name."""
    text = (GUIDES / "Sources.md").read_text(encoding="utf-8")
    for person in json.loads((PEOPLE / "cast.json").read_text(encoding="utf-8")):
        singles = [person[key] for key in ("skin", "eyebrows", "eyelashes", "hair", "hat", "beard") if key in person]
        for piece in (part for entry in singles + person["clothes"] for part in entry.split(":")):
            if f"`{piece}`" not in text:
                yield piece


def script_points(definition):
    """The script guide lists the body points as well."""
    text = (ROOT / "docs/scripting/ScriptGuide.md").read_text(encoding="utf-8")
    body = next(line for line in text.splitlines() if line.startswith("- **Body:**"))
    return set(re.findall(r'`"(\w+)"`', body)) == set(definition.points)


def main():
    definition, check, stale = Definition(), "--check" in sys.argv, []
    for page in sorted(GUIDES.glob("*.md")):
        old = page.read_text(encoding="utf-8")
        new = filled(old, Tables(definition))
        if new != old:
            stale.append(page.name)
            if not check:
                page.write_text(new, encoding="utf-8")
    problems = [f"Sources.md does not name {piece}" for piece in sorted(set(missing_pieces()))]
    if not script_points(definition):
        problems.append("The body points in docs/scripting/ScriptGuide.md are not those of skeleton.json")
    if check:
        problems += [f"{name} is out of date, run tools/avatar/guide_tables.py" for name in stale]
    print("\n".join(problems) or "The guides are up to date")
    sys.exit(bool(problems))


if __name__ == "__main__":
    main()
