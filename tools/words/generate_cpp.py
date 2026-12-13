#!/usr/bin/env python3
"""Writes the table of rude words from a list of dsojevic/profanity-list. The build runs it:
  generate_cpp.py <list.json> <header>
"""
import json
import re
import sys
from pathlib import Path

# Most people mean kisses with it.
HARMLESS = {"xxx"}


def words_of(entries):
    """Each word or phrase with its severity from 1, mild, to 4."""
    words = {}
    for entry in entries:
        for match in entry["match"].split("|"):
            # A * stands where people like to put something else.
            word = " ".join(re.split(r"[ .-]+", match.replace("*", "").lower()))
            if not re.fullmatch(r"[a-z0-9]+( [a-z0-9]+)*", word):
                raise ValueError(f"The table cannot hold an entry of {entry['id']}")
            if word not in HARMLESS:
                words[word] = max(words.get(word, 0), entry["severity"])
    return sorted(words.items())


def main():
    source, header = map(Path, sys.argv[1:])
    words = words_of(json.loads(source.read_text(encoding="utf-8")))
    rows = "".join(f'    {{"{word}", {severity}}},\n' for word, severity in words)
    header.parent.mkdir(parents=True, exist_ok=True)
    header.write_text(
        "// Made by tools/words/generate_cpp.py from github.com/dsojevic/profanity-list.\n"
        "// Copyright 2021 David Sojevic, MIT licence.\n"
        "#pragma once\n\n#include <array>\n#include <string_view>\n\nnamespace vw::words {\n\n"
        "struct RudeWord {\n    std::string_view text;\n    int severity;\n};\n\n"
        "// Sorted by text.\n"
        f"inline constexpr std::array<RudeWord, {len(words)}> kRudeWords{{{{\n{rows}}}}};\n\n"
        "}  // namespace vw::words\n",
        encoding="utf-8")


if __name__ == "__main__":
    main()
