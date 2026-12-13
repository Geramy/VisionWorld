"""Tables of counts: how they are kept, and what is worse than before."""

import csv
from dataclasses import dataclass
from pathlib import Path

SPREAD = " +-%"
# Five runs do not show all that is possible.
LEAST_SPREAD = 0.01


@dataclass(frozen=True)
class Worse:
    view: str
    count: str
    before: float
    now: float

    def __str__(self):
        more = f"{100 * (self.now / self.before - 1):+.0f} %" if self.before else "new"
        return f"{self.view}: {self.before:,.0f} -> {self.now:,.0f} {self.count} ({more})"


def rows_of(text):
    rows = csv.DictReader(line for line in text.splitlines() if line and not line.startswith("#"))
    first = rows.fieldnames[0]
    return {row.pop(first): row for row in rows}


def read(text):
    """The counts by view. Lines with a # say where the table comes from."""
    return {view: {name: float(value) for name, value in row.items() if not name.endswith(SPREAD)}
            for view, row in rows_of(text).items()}


def notes(text):
    return [line[1:].strip() for line in text.splitlines() if line.startswith("#")]


def commit_of(path):
    """The commit that a kept table was measured with."""
    for note in notes(Path(path).read_text()):
        if note.startswith("commit "):
            return note.split()[1].rstrip(",.")
    raise ValueError(f"{path} does not say its commit")


def spread(tables):
    """By which share of the smallest value each count differs between tables of one version, by view."""
    def share(values):
        return max(values) / min(values) - 1 if min(values) > 0 else 0.0

    return {view: {name: share([table[view][name] for table in tables]) for name in row}
            for view, row in tables[0].items()}


def write(table, shares, commit, day):
    """A table to keep. A count that is not always the same has its spread beside it, in percent."""
    names = list(next(iter(table.values())))
    moving = {name for row in shares.values() for name, share in row.items() if share > 0}
    heads = [head for name in names for head in ([name, name + SPREAD] if name in moving else [name])]
    lines = [f"# commit {commit}, {day}", ",".join(["view", *heads])]
    for view, row in table.items():
        values = {name: f"{row[name]:.0f}" for name in names}
        values |= {name + SPREAD: f"{100 * max(shares[view][name], LEAST_SPREAD):.1f}" for name in moving}
        lines.append(",".join([view, *(values[head] for head in heads)]))
    return "\n".join(lines) + "\n"


def allowed(text):
    """By which share each count may grow, by view. The others must stay the same."""
    return {view: {name: float(row.get(name + SPREAD, 0)) / 100 for name in row if not name.endswith(SPREAD)}
            for view, row in rows_of(text).items()}


def worse(before, now, shares):
    """What grew by more than its share. Views that only one side has do not count."""
    return [Worse(view, name, value, now[view][name])
            for view, counts in before.items() if view in now
            for name, value in counts.items()
            if name in now[view] and now[view][name] > value * (1 + shares[view][name])]
