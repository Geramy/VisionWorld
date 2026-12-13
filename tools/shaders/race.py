"""Finds out which way of writing a shader is the fastest without changing the picture.

    python3 tools/shaders/race.py build/release ideas/half ideas/table --parts land

Every folder is one idea. It holds changed copies of shaders of projects/VWClient/src, under
the same names, and new ones for src/Render; all other files are used as they are. The ideas race against the
version of now on the route of vw_frame_times, which says which are BETTER. A Mac's
chip is not a headset's: a winner counts only once the headset has confirmed it, and
someone has to read it before it goes into the app.

With --air it prints what the compiler made of one function instead, to look for floats
that should be halves and for branches and calls that are left.
"""

import argparse
import shutil
import subprocess
import tempfile
from pathlib import Path

ROOT = Path(__file__).resolve().parents[2]
CLIENT = ROOT / "projects/VWClient"
SHADERS = ["Render/Avatar", "Render/CloudNoise", "Render/EdgeShade", "Render/FarLand",
           "Render/GroundNoise", "Render/People", "Render/Plate", "Render/PointColors",
           "Render/Sky", "Render/Terrain", "Render/Water", "Land/Border", "Hud/HoldRing", "Hud/Sign", "Map/Map",
           "Map/MapLand", "Map/OwnLand"]
FLAGS = ["-O2", "-ffast-math", "-I", str(CLIENT / "include")]


def metal(*arguments):
    subprocess.run(["xcrun", "-sdk", "macosx", *map(str, arguments)], check=True)


def sources(idea, folder):
    """The shaders of now with the files of one idea in their place."""
    for part in ("Render", "Land", "Hud", "Map"):
        shutil.copytree(CLIENT / "src" / part, folder / part, ignore=shutil.ignore_patterns("*.mm", "*.cpp"))
    for file in idea.iterdir():
        old = next(folder.glob(f"*/{file.name}"), folder / "Render" / file.name)
        shutil.copy(file, old)
    return folder


def compile_idea(idea, folder):
    source = sources(idea, folder / idea.name)
    objects = []
    for shader in SHADERS:
        objects.append(source / f"{Path(shader).name}.air")
        metal("metal", *FLAGS, "-c", source / f"{shader}.metal", "-o", objects[-1])
    library = folder / f"{idea.name}.metallib"
    metal("metallib", *objects, "-o", library)
    return library


def print_air(idea, name, folder):
    shader, function = name.split(":")
    source = sources(idea, folder / idea.name)
    text = folder / "shader.ll"
    metal("metal", *FLAGS, "-S", "-emit-llvm", next(source.glob(f"*/{shader}.metal")), "-o", text)
    is_inside = False
    for line in text.read_text().splitlines():
        is_inside = is_inside or (line.startswith("define") and f"@{function}(" in line)
        if is_inside:
            print(line)
        if line == "}":
            is_inside = False


def main():
    parser = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    parser.add_argument("build", type=Path, help="where vw_frame_times was built, such as build/release")
    parser.add_argument("ideas", type=Path, nargs="+", help="folders with changed shaders")
    parser.add_argument("--parts", choices=["all", "land", "people"], default="all", help="what to draw")
    parser.add_argument("--rounds", type=int, default=12, help="how often everyone runs (12)")
    parser.add_argument("--keep", type=Path, help="only compile, into this folder")
    parser.add_argument("--air", metavar="FILE:FUNCTION", help="such as Terrain:terrain_fragment")
    options = parser.parse_args()
    with tempfile.TemporaryDirectory() as temporary:
        folder = Path(temporary)
        if options.air:
            for idea in options.ideas:
                print_air(idea, options.air, folder)
            return
        libraries = [compile_idea(idea, folder) for idea in options.ideas]
        if options.keep:
            options.keep.mkdir(parents=True, exist_ok=True)
            for library in libraries:
                shutil.copy(library, options.keep)
            return
        program = options.build / "projects/VWFrameTimes/vw_frame_times"
        subprocess.run([program, "-Against", ",".join(map(str, libraries)), "-Parts", options.parts,
                        "-Turns", str(options.rounds)], check=True)


if __name__ == "__main__":
    main()
