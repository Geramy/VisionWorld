"""Checks scripts with Luau's own type checker and our definition of everything a script can use:
  check_types.py LUAU_ANALYZE SCRIPT...
"""
import re
import subprocess
import sys
import tempfile
from pathlib import Path

DEFINITION = Path(__file__).resolve().parents[2] / "docs/create/scripts/definition.luau"
EVENT = re.compile(r"^    (\w+): \(\((.*?)\) -> (.*?)\)\?,", re.MULTILINE)
GLOBAL_FUNCTION = re.compile(r"^function (\w+)\(([^)]*)\)", re.MULTILINE)
PLACE = re.compile(r"\((\d+),(\d+)\): (.*)")


def events():
    return {name: (wanted, answer) for name, wanted, answer in EVENT.findall(DEFINITION.read_text(encoding="utf-8"))}


def with_types(script, known, problems):
    """The world knows what it hands to an event, so nobody has to write the types."""
    def one(found):
        name, own = found[1], [word.strip() for word in found[2].split(",") if word.strip()]
        if name not in known:
            problems.append((script[:found.start()].count("\n") + 1, f"'{name}' is not an event. Write 'local function {name}'"))
            return found[0]
        wanted, answer = known[name]
        types = [part.split(":")[1].strip() for part in wanted.split(",") if part]
        if len(own) > len(types):
            problems.append((script[:found.start()].count("\n") + 1, f"'{name}' gets only ({wanted})"))
            return found[0]
        typed = ", ".join(word if ":" in word else f"{word}: {kind}" for word, kind in zip(own, types))
        return f"function {name}({typed}): {answer}"
    return GLOBAL_FUNCTION.sub(one, script)


def check(analyzer, file):
    """Pairs of a line and what is wrong there."""
    script, known, problems = Path(file).read_text(encoding="utf-8"), events(), []
    typed = with_types(script, known, problems)
    used = ", ".join(f"{name} = {name}" for name, _ in GLOBAL_FUNCTION.findall(script) if name in known)
    before = DEFINITION.read_text(encoding="utf-8")
    with tempfile.TemporaryDirectory() as folder:
        whole = Path(folder) / "script.luau"
        whole.write_text(f"{before}\n{typed}\nlocal _events: Events = {{{used}}}\n", encoding="utf-8")
        said = subprocess.run([analyzer, "--mode=strict", str(whole)], capture_output=True, text=True)
    lines = before.count("\n") + 1
    for line, _, text in PLACE.findall(said.stdout + said.stderr):
        is_ours = int(line) <= lines or int(line) > lines + typed.count("\n") + 1
        if not is_ours or text.startswith(("TypeError", "SyntaxError")):
            problems.append((int(line) - lines, text))
    if said.returncode and not problems:
        problems.append((0, (said.stdout + said.stderr).strip()))
    return sorted(problems)


def main():
    found = [(file, line, text) for file in sys.argv[2:] for line, text in check(sys.argv[1], file)]
    for file, line, text in found:
        print(f"{file}:{line}: {text}")
    sys.exit(bool(found))


if __name__ == "__main__":
    main()
