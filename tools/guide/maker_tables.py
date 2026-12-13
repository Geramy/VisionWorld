#!/usr/bin/env python3
"""Fills the tables of docs/create and of the script guide from the code, and looks for links that lead nowhere:
  python3 tools/guide/maker_tables.py [--check]
Works like tools/avatar/guide_tables.py, whose tables can be used here as well.
"""
import csv
import json
import math
import re
import sys
from pathlib import Path

sys.path.insert(0, str(Path(__file__).parent))
sys.path.insert(0, str(Path(__file__).parents[1] / "avatar"))

from code_numbers import ROOT, CodeNumbers  # noqa: E402
from definition import Definition  # noqa: E402
from glb import Glb  # noqa: E402
from guide_tables import MARKED, Tables, table  # noqa: E402
from script_definition import FOLDER, ScriptDefinition  # noqa: E402

PAGES = ROOT / "docs/create"
SCRIPT_GUIDE = ROOT / "docs/scripting/ScriptGuide.md"
SCRIPTS = ScriptDefinition()
MEASURED = json.loads(Path(__file__).with_name("measured.json").read_text(encoding="utf-8"))
MODELS = ROOT / "tools/performance/baseline/models.csv"
LINK = re.compile(r"\]\((?!https?:|mailto:)([^)#\s]*)(?:#([^)\s]+))?\)")
CODE = re.compile(r"```.*?```", re.DOTALL)
MEGABYTE = 1 << 20
# What the headset shows on average, measured by others; textures.py calculates with about 30.
PIXELS_PER_DEGREE = 34
PIXELS_AT_A_METRE = PIXELS_PER_DEGREE * math.degrees(1)


def rows_of_models():
    lines = [line for line in MODELS.read_text(encoding="utf-8").splitlines() if not line.startswith("#")]
    return {(row["group"], row["case"]): row for row in csv.DictReader(lines)}


def costs(row):
    """Milliseconds of the Mac, measured, and of the headset, calculated and therefore rounded."""
    headset = float(row["M2 headset calculated"])
    return f"{float(row['chip best']):.2f} ms", f"about {headset:.{1 if headset < 10 else 0}f} ms"


ROWS = rows_of_models()
COSTS = {case: costs(row) for case, row in ROWS.items()}
TRIANGLES = {case: int(row["triangles"]) for case, row in ROWS.items()}
MAC, HEADSET = "Mac, measured", "First headset, calculated"


def rounded(metres):
    digits = 2 if metres < 100 else 1
    step = 10 ** (math.floor(math.log10(metres)) - digits + 1)
    return f"{round(metres / step) * step:g}"


def packed_bytes(side, all_sizes=True):
    """ASTC 8x8: 16 bytes for each block of 8 x 8 points."""
    total = 0
    while side:
        total += math.ceil(side / 8) ** 2 * 16
        side = side // 2 if all_sizes else 0
    return total


class MakerTables(Tables):
    def limits_of_a_file(self):
        limits = CodeNumbers("VWShared/include/VWShared/Things/ImportLimits.hpp")
        if not limits.is_there:
            return None
        placed = CodeNumbers("VWShared/include/VWShared/Things/ThingSize.hpp")["kLargest"]
        return table(["One file", "At most"], [
            ["Triangles of the finest version, to be placed in the world", f"{limits['kPlacedTriangles']:,}"],
            ["Shape, after packing", f"{limits['kShapeBytes'] // MEGABYTE} MB"],
            ["Pages of pictures, after packing", f"{limits['kPages']}, each up to {limits['kPageBytes'] // MEGABYTE} MB"],
            ["Materials", limits["kMaterials"]],
            ["Longest side when it is imported", f"{limits['kShortestMillimetres'] / 10:g} cm to {limits['kLongestMillimetres'] / 1000:g} m"],
            ["Longest side when it stands in the world", f"{placed / 1000:g} m"],
            ["The .glb that the app opens", f"{limits['kOpenedBytes'] // MEGABYTE} MB, pictures of {limits['kOpenedPictureSide']:,} points a side"]])

    def square_of_land(self):
        limits = CodeNumbers("VWLand/include/VWLand/Things/ThingLimits.hpp")
        shared = CodeNumbers("VWShared/include/VWShared/Things/ImportLimits.hpp")
        triangles = shared["kPlacedTriangles"] if shared.is_there else limits["triangles"]
        return table(["On each square of 32 x 32 m", "At most"],
                     [["Things", limits["things"]], ["Triangles, the finest version of each thing", f"{triangles:,}"]])

    def picture_memory(self):
        rows = []
        for side in (2048, 1024, 512, 256, 128):
            plain = 4 * sum((side >> step) ** 2 for step in range(side.bit_length()))
            rows.append([f"{side} x {side}", f"{packed_bytes(side) / MEGABYTE:.2f} MB", f"{plain / MEGABYTE:.1f} MB"])
        return table(["Picture", "In our world, with all smaller sizes", "The same unpacked"], rows)

    def picture_sizes(self):
        """PictureUse.cpp and tools/avatar/packing/textures.py: 0.6 mm is the finest that is kept."""
        textures = (ROOT / "tools/avatar/packing/textures.py").read_text(encoding="utf-8")
        finest = float(re.search(r"FINEST_AT_1_METRE = ([\d.]+)", textures)[1])
        sides = [128, 256, 512]
        rows = [[f"up to {side * finest * 100:.0f} cm", f"{side} x {side}"] for side in sides]
        return table(["How long the picture is on the object", "Picture that is enough"],
                     rows + [["longer", "1024 x 1024, or a smaller one that repeats"]])

    def triangle_distances(self):
        models = CodeNumbers("VWClientCore/include/VWClientCore/Scene/SceneModels.hpp")
        rows = []
        for centimetres in (0.5, 1, 2, 5, 10, 25):
            area = math.sqrt(3) / 4 * (centimetres / 100) ** 2
            metres = PIXELS_AT_A_METRE * math.sqrt(models["kFacing"] * area / models["kSmallestTriangle"])
            rows.append([f"{centimetres:g} cm", f"{rounded(metres)} m"])
        return table(["Usual side of a triangle", "Up close enough until"], rows)

    def own_shapes(self):
        header = CodeNumbers("VWShared/include/VWShared/Things/Shape.hpp")
        shapes = re.findall(r'ShapeFacts\{Shape::\w+, "(\w+)", (\d+)', header.text)
        return table(["Shape", "Triangles"], [[name, count] for name, count in shapes])


    def versions_of_the_chair(self):
        models = CodeNumbers("VWClientCore/include/VWClientCore/Scene/SceneModels.hpp")
        file = Glb((PAGES / "examples/chair.glb").read_bytes())
        meshes = sorted(file.list("meshes"), key=lambda mesh: mesh["name"])
        rows, last = [], 0
        for number, mesh in enumerate(meshes):
            part = mesh["primitives"][0]
            points, corners = file.rows(part["attributes"]["POSITION"]), file.values(part["indices"])[0]
            around = math.dist(*[[edge(point[axis] for point in points) for axis in range(3)] for edge in (min, max)]) / 2
            sides = [[[b - a for a, b in zip(points[corners[at]], points[corners[at + to]])] for to in (1, 2)]
                     for at in range(0, len(corners), 3)]
            area = sum(math.sqrt(max(sum(a * a for a in u) * sum(b * b for b in v) - sum(a * b for a, b in zip(u, v)) ** 2, 0))
                       for u, v in sides) / 2 / len(sides)
            until = around + PIXELS_AT_A_METRE * math.sqrt(models["kFacing"] * area / models["kSmallestTriangle"])
            is_last = number == len(meshes) - 1
            rows.append([f"`{mesh['name']}`", len(sides), f"from {last} m on" if is_last else f"{last} to {rounded(until)} m"])
            last = rounded(until)
        return table(["Version", "Triangles", "Used"], rows)

    def measured(self, name, *head):
        return table(head, MEASURED[name]["rows"]) + f"\n*{MEASURED[name]['about']}.*\n"

    def measured_things(self):
        return self.measured("things", "The same town", "Triangles in the whole picture", "Time for the things")

    def measured_people(self):
        return self.measured("people", "The nearest at", "Time for all 200")

    def measured_pictures(self):
        return self.measured("pictures", "The picture repeats", "Time for the whole view")


    def cost_of_triangles(self):
        return table(["One thing near by, with", MAC, HEADSET],
                     [[f"{count:,} triangles", *COSTS["one near", f"{count} triangles"]]
                      for count in (1_000, 10_000, 50_000, 100_000, 300_000, 1_000_000)])

    def cost_of_versions(self):
        rows = []
        for count in (10_000, 100_000, 300_000):
            alone, more = (COSTS[f"200 things with {what}", f"{count} triangles"] for what in ("one version", "all versions"))
            rows.append([f"{count:,} triangles each", alone[0], more[0], alone[1], more[1]])
        return table(["200 things of", "Mac, one version", "Mac, all versions", "Headset, one version", "Headset, all versions"], rows)

    def cost_of_corners(self):
        rows = []
        for count in (100_000, 300_000, 1_000_000):
            rows.append([f"{count:,}", COSTS["corners", f"{count} ordered"][0], COSTS["corners", f"{count} not shared"][0]])
        return table(["Triangles", "Smooth, points shared", "Flat, no point shared"], rows)

    def cost_of_sizes(self):
        return table(["Each triangle covers", "Triangles for the whole view", MAC, HEADSET],
                     [[f"{size:,} points of the display" if size > 1 else "1 point", f"{TRIANGLES['size of triangles', f'{size} pixels each']:,}",
                       *COSTS["size of triangles", f"{size} pixels each"]] for size in (3_000, 200, 50, 16, 8, 4, 2, 1)])

    def cost_of_chairs(self):
        return table(["100 chairs of 20,000 triangles", MAC, HEADSET],
                     [["Only the finest version", *COSTS["100 chairs", "one version"]],
                      ["All versions", *COSTS["100 chairs", "all versions"]]])

    def cost_of_layers(self):
        rows = []
        for count in (1, 2, 4, 8):
            solid, cut, glass = (COSTS["layers", f"{count} {what}"] for what in ("solid", "cut out", "see-through"))
            rows.append([count, solid[0], cut[0], glass[0], glass[1]])
        return table(["Layers over the whole view", "Opaque", "Mask, half of it holes", "Blend", "Blend on the first headset, calculated"], rows)

    def cost_of_materials(self):
        return table(["One thing over the whole view, with", MAC],
                     [[what, COSTS[key][0]] for what, key in (
                         ("1 material", ("materials", "1 materials")), ("256 materials", ("materials", "256 materials")),
                         ("1 page of pictures", ("pages", "1 of 1024")), ("32 pages of pictures", ("pages", "32 of 1024")),
                         ("32 pages, and normal maps", ("pages", "32 of 1024 with slopes")))])

    def script_events(self):
        return table(["Event", "When"], SCRIPTS.members("Events"))

    def script_functions(self):
        return table(["Function", "What it does"], SCRIPTS.functions())

    def script_object(self):
        return table(["Function", "What it does"], SCRIPTS.members("Object", "object:"))

    def script_player(self):
        return table(["Function", "What it does"], SCRIPTS.members("Player", "player:"))

    def script_timer(self):
        return table(["Function", "What it does"], SCRIPTS.members("Timer", "timer:"))

    def __getattr__(self, name):
        """`example_door` is the text of scripts/door.luau."""
        if not name.startswith("example_"):
            raise AttributeError(name)
        script = (FOLDER / f"{name.removeprefix('example_')}.luau").read_text(encoding="utf-8")
        return lambda: f"\n```lua\n{script}```\n"


def anchors(text):
    for title in re.findall(r"^#+ (.+)$", CODE.sub("", text), re.MULTILINE):
        yield re.sub(r"[^\w\- ]", "", re.sub(r"\]\([^)]*\)", "]", title).lower()).replace(" ", "-")


def broken_links(page, text):
    for place, anchor in LINK.findall(CODE.sub("", text)):
        target = (page.parent / place).resolve() if place else page
        if not target.exists():
            yield f"{page.relative_to(ROOT)}: {place} does not exist"
        elif anchor and target.suffix == ".md" and anchor not in anchors(target.read_text(encoding="utf-8")):
            yield f"{page.relative_to(ROOT)}: {place or page.name} has no heading #{anchor}"


def renewed(text, tables):
    """A table stays as it is while the code that decides it is not there yet."""
    def one(found):
        made = getattr(tables, found[2].replace("-", "_"))()
        return found[0] if made is None else found[1] + "\n" + made + "\n" + found[3]
    return MARKED.sub(one, text)


def main():
    check, tables, problems = "--check" in sys.argv, MakerTables(Definition()), []
    for page in [*sorted(PAGES.rglob("*.md")), SCRIPT_GUIDE]:
        old = page.read_text(encoding="utf-8")
        new = renewed(old, tables)
        if new != old and check:
            problems.append(f"{page.relative_to(ROOT)} is out of date, run tools/guide/maker_tables.py")
        elif new != old:
            page.write_text(new, encoding="utf-8")
        problems += broken_links(page, new)
    print("\n".join(problems) or "The guide for makers is up to date")
    sys.exit(bool(problems))


if __name__ == "__main__":
    main()
