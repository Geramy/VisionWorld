#!/usr/bin/env python3
"""Looks at people in motion from all sides, for body or background where cloth should be,
and for cloth that is pulled out of shape:
  Blender --background --python tools/avatar/check_openings.py -- <file.glb ...> [slider=amount ...]
Walks, runs and jumps come from people/steps.json, which write_steps.cpp writes with the
app's own code; sitting down and raised arms from people/poses.py. Fails when something shows.
Then looks into the edges of clothes from 0.25 to 1.5 m away, where nobody may see the back
of cloth or through the body.
The finest version is judged by what its clothes cover at rest, and the simpler ones by the
finest. So cloth that tears apart in the finest one itself is not found.
With sliders, the body changes but the clothes have to cover as much as before.
"""
import json
import sys
from collections import namedtuple
from pathlib import Path

import numpy as np
from mathutils import Quaternion

sys.path.insert(0, str(Path(__file__).parent))

from definition import Definition  # noqa: E402
from glb import Glb  # noqa: E402
from people.looks import STEP, Look, Samples  # noqa: E402
from people.openings import (  # noqa: E402
    CLOTH, NOTHING, OTHER, SIDES, SKIN, Person, comes_through, hidden, patches, stretch)
from people.peeping import Peeping  # noqa: E402
from people.poses import pose  # noqa: E402
from people.posing import STANDING  # noqa: E402

STEPS = Path(__file__).parent / "people/steps.json"
# How many cells a fault must be wide and high, for each version. The further away a version
# is drawn, the less its outline fits.
WIDTHS = (2, 3, 4, 6, 10)
# And so far behind or in front of the finest one cloth is in a wrong place, in metres.
APART = (0.0, 0.05, 0.07, 0.10, 0.15)
EDGEWAYS = 0.1  # What is seen at a smaller angle than this has no clear side.
POSES, STEPS_TO_POSE = ("sitting", "arms_up"), 5
PEEP_EVERY = 4
Opening = namedtuple("Opening", "area level motion number side bone shows")


def motions():
    """(name, number, turns, hips in lengths of the leg)"""
    for name, steps in json.loads(STEPS.read_text(encoding="utf-8")).items():
        for number, step in enumerate(steps):
            turns = {bone: Quaternion(turn) for bone, turn in step["turns"].items()}
            yield name, number, {**STANDING, **turns}, step["hips"]
    standing = pose("standing")[0]
    for name in POSES:
        turns, up = pose(name)
        for number in range(STEPS_TO_POSE):
            share = (number + 1) / STEPS_TO_POSE
            yield name, number, {bone: standing.get(bone, Quaternion()).slerp(turn, share)
                                 for bone, turn in turns.items()}, (0, 1 + up * share, 0)


def name_of(kind):
    return {-1: "background", NOTHING: "background", OTHER: "head", SKIN: "skin"}.get(kind, f"Clothes{kind - CLOTH}")


def unlike(look, kinds, near, near_kinds, apart):
    """Where a simple version shows something else than the finest, which has clothes there
    or nothing at all. An arm may be a little in front of where it is in the finest."""
    in_front = (kinds != NOTHING) & (look.near > near.near + apart)
    return np.where(near_kinds >= CLOTH, ((kinds != near_kinds) | (look.near < near.near - apart)) & ~in_front,
                    (near_kinds == NOTHING) & (kinds >= CLOTH))


class Inspection:
    """All that was found at one person."""

    def __init__(self, person):
        self.person = person
        self.samples = [Samples(surface) for surface in person.levels]
        self.covered, self.deep = hidden(person.usual, person.helpers)
        self.openings, self.outside = [], set()
        self.peeps = [Peeping(surface, CLOTH, person.helpers) for surface in person.levels]
        # For each version, how far each triangle was stretched at most, and when.
        self.pulled = [(np.zeros(len(surface.kinds)), [""] * len(surface.kinds)) for surface in person.levels]
        for motion in motions():
            self._inspect(*motion)

    def _inspect(self, motion, number, turns, hips):
        person, (x, y, z) = self.person, hips
        rest = next(place for name, place, _ in person.bones if name == "hips")
        hips = (x * rest.y - rest.x, (y - 1) * rest.y, z * rest.y - rest.z)
        posed = [person.posed(level, turns, hips) for level in range(len(person.levels))]
        for surface, after, (most, when) in zip(person.levels, posed, self.pulled):
            times = stretch(surface, after)
            for index in np.nonzero(times > most)[0]:
                most[index], when[index] = times[index], f"{motion} {number}"
        if number % PEEP_EVERY == 0:
            for peep, surface in zip(self.peeps, posed):
                peep.look(surface, person.placed(turns, hips), f"{motion} {number}")
        places = [sample.places(surface) for sample, surface in zip(self.samples, posed)]
        bones, outwards = person.placed(turns, hips), [surface.normals() for surface in posed]
        for side in SIDES:
            looks = [Look(place, sample.triangles, side, np.array(bones["hips"]))
                     for place, sample in zip(places, self.samples)]
            kinds = [np.where(look.found < 0, NOTHING, surface.kinds[look.found])
                     for look, surface in zip(looks, person.levels)]
            for level, look in enumerate(looks):
                inside = outwards[level][look.found] @ look.towards < -EDGEWAYS
                faults = [(patch, None) for patch in self._faults(level, looks, kinds, inside)]
                # The skin is closed. Who sees its inside looks into a body that was cut open.
                faults += [(patch, "hollow body") for patch in patches((kinds[level] == SKIN) & inside, WIDTHS[level])]
                for patch, shows in faults:
                    at = look.middle(patch)
                    bone = min(bones, key=lambda name: np.linalg.norm(look.across(np.array(bones[name]) - at)))
                    self.openings.append(Opening(patch.sum() * STEP ** 2 * 1e4, level, motion, number, side, bone,
                                                 shows or name_of(np.bincount(kinds[level][patch]).argmax())))

    def _faults(self, level, looks, kinds, inside):
        if level:
            return patches(unlike(looks[level], kinds[level], looks[0], kinds[0], APART[level]), WIDTHS[level])
        seen = looks[0].found
        # Below a hem, a leg is seen in front of the inside of the cloth. That is no fault.
        outside = np.where(inside & (kinds[0] >= CLOTH), NOTHING, kinds[0])
        found = [patch for patch in patches(self.covered[seen] & (seen >= 0) & ~inside, WIDTHS[0])
                 if comes_through(patch, outside)]
        deep = self.deep[seen] & (seen >= 0)
        for patch in found:
            deep &= ~patch
        found += patches(deep, WIDTHS[0])
        self.outside.update(index for patch in found for index in seen[patch].tolist())
        return found

    def report(self, name):
        """Prints what was found. Returns whether there was anything."""
        groups = {}
        for opening in sorted(self.openings, reverse=True):
            groups.setdefault((opening.level, opening.shows, opening.bone), []).append(opening)
        print(f"{name}: {len(self.openings)} openings, {len(self.outside)} covered triangles come out")
        for (level, shows, bone), same in sorted(groups.items(), key=lambda group: (group[0][0], -group[1][0].area)):
            worst = same[0]
            print(f"  version {level}: {shows} at {bone}, {worst.area:.1f} cm2 in {worst.motion} {worst.number} "
                  f"from {worst.side}, {len(same)} times")
        for level, (most, when) in enumerate(self.pulled):
            if most.any():
                worst, surface = most.argmax(), self.person.levels[level]
                print(f"  version {level}: {np.count_nonzero(most)} triangles pulled out of shape, worst "
                      f"{most[worst]:.1f} times in {when[worst]}, {name_of(surface.kinds[worst])} that rests at "
                      f"{np.round(surface.middles()[worst], 2).tolist()}")
        peeped = [peep.report(level, name_of) for level, peep in enumerate(self.peeps)]
        return bool(groups) or any(peeped) or any(most.any() for most, _ in self.pulled)


def main():
    words = sys.argv[sys.argv.index("--") + 1:]
    look = {name: float(amount) for name, amount in (word.split("=") for word in words if "=" in word)}
    found = []
    for file in (Path(word) for word in words if "=" not in word):
        slides = np.load(file.with_suffix(".slides.npz")) if look else None
        person = Person(Glb(file.read_bytes()), Definition(), look, slides)
        found.append(Inspection(person).report(file.stem + "".join(f" {name}={look[name]:g}" for name in look)))
    sys.exit(any(found))


if __name__ == "__main__":
    main()
