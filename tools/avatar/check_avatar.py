#!/usr/bin/env python3
"""Checks whether a body, a head or a whole person fits the Vision World skeleton:
  python3 tools/avatar/check_avatar.py <file.glb> [more files]
Ends with 1 if a file has problems. Advice does not count as a problem.
docs/avatar/Checking.md explains every message.
"""
import sys
from pathlib import Path

sys.path.insert(0, str(Path(__file__).parent))

from checking.bones import check_binding, check_bones, check_pose, check_size  # noqa: E402
from checking.extras import check_budgets, check_points, check_shapes  # noqa: E402
from checking.messages import finding  # noqa: E402
from checking.model import Model  # noqa: E402
from checking.skin import check_seam, check_weights  # noqa: E402
from definition import Definition  # noqa: E402
from glb import BadFile, Glb  # noqa: E402

DAMAGED = (KeyError, IndexError, TypeError, ValueError)


def check(data, definition=None):
    """All findings for the bytes of a .glb file, the worst first."""
    definition = definition or Definition()
    try:
        model = Model(Glb(data), len(data))
        found = list(look_at(model, definition))
    except BadFile as error:
        found = [finding("unreadable", why=error)]
    except DAMAGED as error:
        found = [finding("unreadable", why=f"The file is damaged ({type(error).__name__}: {error}).")]
    return sorted(found, key=lambda one: not one.problem)


def look_at(model, definition):
    if not model.mesh("Head") and not model.mesh("Body"):
        yield finding("nothing")
        return
    sizes = list(check_size(model, definition))
    yield from sizes
    yield from check_bones(model, definition)
    yield from check_weights(model, definition)
    if not any(one.name in ("centimetres", "facing", "scaled") for one in sizes):
        # With wrong units or directions, every one of these would complain as well.
        yield from check_binding(model)
        yield from check_pose(model, definition)
        yield from check_seam(model, definition)
        yield from check_points(model, definition)
    yield from check_shapes(model, definition)
    yield from check_budgets(model, definition)


def main():
    files = [Path(name) for name in sys.argv[1:]]
    if not files:
        sys.exit(__doc__)
    failed = False
    for file in files:
        try:
            found = check(file.read_bytes())
        except OSError as error:
            sys.exit(f"{file}: {error.strerror}")
        problems = sum(one.problem for one in found)
        failed |= problems > 0
        print(f"{file.name}: " + (f"{problems} problem{'s' * (problems != 1)}" if problems else "fits the skeleton"))
        for one in found:
            print(one)
    sys.exit(failed)


if __name__ == "__main__":
    main()
