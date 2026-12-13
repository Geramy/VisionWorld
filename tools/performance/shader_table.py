"""What a run of vw_frame_times says about every shader: the dearest ones, and what changed between two runs."""

import csv
import statistics
from dataclasses import dataclass, field

WHOLE = "(whole)"
MILLION = 1e6
# Fewer corners than that have no price of their own: the start of a pass costs more.
FEWEST_CORNERS = 1000
# A time has to change by so much more than its spread, and by this share, to be named.
LEAST_CHANGE = 0.05


def number(row, name):
    return float(row.get(name) or 0)


def price(row):
    """Milliseconds of one picture for its pixels and for its corners, worked out from the price of a million."""
    pixels = number(row, "seen pixels") / MILLION * number(row, "ms for 1M pixels")
    corners = number(row, "corners") / MILLION * number(row, "ms for 1M corners")
    return pixels, corners if number(row, "corners") >= FEWEST_CORNERS else 0.0


@dataclass
class Run:
    # By view and shader.
    times: dict = field(default_factory=dict)
    # By the name of one function.
    counts: dict = field(default_factory=dict)

    @staticmethod
    def read(text):
        run = Run()
        tables, rows = [], []
        for line in text.splitlines() + [""]:
            if line.startswith(("view,", "shader,")) or rows:
                rows += [line] if line and not line.startswith("#") else []
            if not line and rows:
                tables.append(list(csv.DictReader(rows)))
                rows = []
        for table in tables:
            for row in table:
                if "view" in row:
                    run.times[(row["view"], row["shader"])] = row
                else:
                    run.counts[row["shader"]] = {name: int(value) for name, value in row.items() if name != "shader"}
        return run


def gain(row):
    """Milliseconds that the whole picture gets shorter: with one even color in the place of a solid shader, and
    without one that is see-through, as there its very existence costs. And its corners."""
    is_glass = "(see-through)" in row["shader"]
    return max(number(row, "without ms" if is_glass else "look ms"), 0.0) + (0.0 if is_glass else price(row)[1])


def ranking(run):
    lines = []
    for view in dict.fromkeys(view for view, _ in run.times):
        rows = {shader: row for (of, shader), row in run.times.items() if of == view}
        whole = rows.pop(WHOLE)
        picture, even = number(whole, "picture ms"), number(whole, "picture ms") - number(whole, "look ms")
        lines += [f"{view}: {picture:.3f} ms a picture, {even:.3f} ms with one even color for every pixel",
                  f"  {'gain':>6} {'share':>6}  {'alone':>6} {'pixels':>7} {'corners':>7}  {'M seen':>6} {'ms/M':>6} {'+-':>5} {'least':>6}  shader"]
        prices = {shader: price(row) for shader, row in rows.items()}
        for shader in sorted(prices, key=lambda each: -gain(rows[each])):
            row, (pixels, corners) = rows[shader], prices[shader]
            lines.append(f"  {gain(row):6.3f} {100 * gain(row) / picture:5.0f}%"
                         f"  {pixels + corners:6.3f} {pixels:7.3f} {corners:7.3f}"
                         f"  {number(row, 'seen pixels') / MILLION:6.2f} {number(row, 'ms for 1M pixels'):6.3f}"
                         f" {number(row, 'spread'):5.3f} {number(row, 'ms for 1M even pixels'):6.3f}  {shader}")
        total = sum(sum(each) for each in prices.values())
        gains = sum(gain(row) for row in rows.values())
        lines += [f"  {gains:6.3f} all gains, {total:.3f} all alone, {100 * (total / picture - 1):+.0f} % beside the whole picture", ""]
    if run.counts:
        names = list(next(iter(run.counts.values())))
        lines.append("  ".join(f"{name:>14}" for name in names) + "  shader")
        for shader, counts in sorted(run.counts.items(), key=lambda each: -each[1][names[0]]):
            lines.append("  ".join(f"{counts[name]:14}" for name in names) + f"  {shader}")
    return "\n".join(lines)


def raced(before, now):
    """Whole pictures of two versions, from several runs of each: the middle run, and the fastest and slowest."""
    lines = [f"{'ms a picture':14} {'before':>24} {'now':>24}"]
    for view, _ in before[0].times:
        sides = [sorted(number(run.times[view, WHOLE], "picture ms") for run in runs) for runs in (before, now)]
        one, other = (statistics.median(times) for times in sides)
        is_clear = sides[0][0] > sides[1][-1] or sides[1][0] > sides[0][-1]
        lines.append(f"{view:14} " + " ".join(f"{middle:8.3f} ({times[0]:.3f}-{times[-1]:.3f})"
                                             for middle, times in zip((one, other), sides))
                     + f"  {100 * (other / one - 1):+.1f} %" + ("" if is_clear else ", within the spread"))
    return "\n".join(lines)


def changes(before, now):
    """Every count that changed, and the times that changed by more than both runs' spread."""
    lines = []
    for shader in sorted(before.counts.keys() | now.counts.keys()):
        old, new = before.counts.get(shader), now.counts.get(shader)
        if old is None or new is None:
            lines.append(f"{shader}: {'new' if old is None else 'gone'}")
        elif old != new:
            lines.append(f"{shader}: " + ", ".join(f"{name} {old.get(name, 0)} -> {new[name]}"
                                                  for name in new if new[name] != old.get(name, 0)))
    for key in [key for key in before.times if key in now.times and key[1] != WHOLE]:
        old, new = before.times[key], now.times[key]
        one, other = number(old, "ms for 1M pixels"), number(new, "ms for 1M pixels")
        if abs(other - one) > number(old, "spread") + number(new, "spread") + LEAST_CHANGE * one:
            word = "dearer" if other > one else "cheaper"
            lines.append(f"{key[0]}, {key[1]}: {word}, {one:.3f} -> {other:.3f} ms for a million pixels "
                         f"({100 * (other / one - 1) if one else 0:+.0f} %)")
        if number(old, "seen pixels") and abs(number(new, "seen pixels") / number(old, "seen pixels") - 1) > 0.01:
            lines.append(f"{key[0]}, {key[1]}: {number(old, 'seen pixels'):,.0f} -> {number(new, 'seen pixels'):,.0f} pixels seen")
        if old["corners"] != new["corners"]:
            lines.append(f"{key[0]}, {key[1]}: {int(old['corners']):,} -> {int(new['corners']):,} corners")
    return "\n".join(lines) or "No shader changed by more than the spread."
