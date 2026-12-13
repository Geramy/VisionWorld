"""Runs the scripts of the guide with pretend players and fast time, and compares what happens:
  replay_scripts.py LUAU
Each file in replays/ says what people do, and what has to come of it.
"""
import subprocess
import sys
import tempfile
from pathlib import Path

HERE = Path(__file__).resolve().parent
SCRIPTS = HERE.parents[1] / "docs/create/scripts"


def replay(luau, name):
    parts = [HERE / "test_world.luau", SCRIPTS / f"{name}.luau", HERE / f"replays/{name}.luau"]
    played = parts[-1].read_text(encoding="utf-8")
    expected = played.split("--[[ expected\n")[1].split("]]")[0]
    with tempfile.TemporaryDirectory() as folder:
        whole = Path(folder) / f"{name}.luau"
        whole.write_text("\n".join(f"do\n{part.read_text(encoding='utf-8')}\nend" for part in parts), encoding="utf-8")
        said = subprocess.run([luau, str(whole)], capture_output=True, text=True)
    return said.stdout + said.stderr, expected


def main():
    wrong = False
    for script in sorted(SCRIPTS.glob("*.luau")):
        if script.stem == "definition":
            continue
        happened, expected = replay(sys.argv[1], script.stem)
        is_right = happened == expected
        wrong |= not is_right
        print(f"{script.stem}: " + ("as expected" if is_right else f"not as expected, but:\n{happened}"))
    sys.exit(wrong)


if __name__ == "__main__":
    main()
