"""What a script can use, read from docs/create/scripts/definition.luau."""
import re

from code_numbers import ROOT

FOLDER = ROOT / "docs/create/scripts"
TYPE = re.compile(r"^export type (\w+) = \{\n(.*?)^\}", re.MULTILINE | re.DOTALL)
MEMBER = re.compile(r"^    (\w+): (.*?), -- (.*)$", re.MULTILINE)
FREE = re.compile(r"^local (\w+): (\(.*) = nil :: any -- (.*)$", re.MULTILINE)
CALL = re.compile(r"(?:<\w+>)?\((.*)\) -> (\w+|\(\))$")


class ScriptDefinition:
    def __init__(self):
        text = (FOLDER / "definition.luau").read_text(encoding="utf-8")
        self.types = {name: MEMBER.findall(body) for name, body in TYPE.findall(text)}
        self.free = FREE.findall(text)

    @staticmethod
    def written(owner, name, kind):
        """`object:turnTo(degrees: number, seconds: number)` from the type of one function."""
        kind = kind.removeprefix("(").removesuffix(")?") if kind.endswith(")?") else kind
        takes, answer = CALL.match(kind).groups()
        takes = re.sub(r"^self: \w+(, )?", "", takes)
        return f"`{owner}{name}({takes})" + ("`" if answer == "()" else f": {answer}`")

    def members(self, kind, owner=""):
        return [[self.written(owner, name, wanted), text] for name, wanted, text in self.types[kind]]

    def functions(self):
        return [[self.written("", name, wanted), text] for name, wanted, text in self.free]

