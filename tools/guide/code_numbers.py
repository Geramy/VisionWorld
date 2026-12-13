"""Reads the numbers of the guide for makers from the headers that decide them."""
import re
from pathlib import Path

ROOT = Path(__file__).resolve().parents[2]
NUMBER = re.compile(r"([\d'.]+)(?:[uU]|[fF])?(?:\s*<<\s*(\d+)[uU]?)?\Z")


class CodeNumbers:
    """The constants of one header, by their names."""

    def __init__(self, header):
        self.path = ROOT / "projects" / header
        self.text = self.path.read_text(encoding="utf-8") if self.path.exists() else None

    @property
    def is_there(self):
        return self.text is not None

    def __getitem__(self, name):
        found = re.findall(rf"\b{name}\s*(?:=\s*|\{{)([^;,}}]+)", self.text)
        number = NUMBER.match(found[0].strip()) if found else None
        if not number:
            raise KeyError(f"{self.path.relative_to(ROOT)} has no number {name} any more")
        value = number[1].replace("'", "")
        return float(value) if "." in value else int(value) << int(number[2] or 0)
