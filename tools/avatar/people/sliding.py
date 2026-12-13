"""What the sliders do to the form of one person and all that they wear: how far each
point moves at rest when a slider is at one of its ends. Clothes hang on the same points
of the skin as before, so they move with it and keep their distance."""
import json
from pathlib import Path

import numpy as np

from .rest_pose import Posing

FORMS = json.loads(Path(__file__).with_name("sliders.json").read_text(encoding="utf-8"))
ENDS = {"low": "-", "high": "+"}
SMALLEST = 0.0002  # Metres. Less cannot be seen.
# These sit elsewhere in another face. All other bones stay where they are, as the app
# moves them by the lengths in skeleton.json.
LOOSE, LOOSE_IN = ("leftEye", "rightEye", "jaw"), "head"


def all_slides(definition):
    """Names such as belly+ and belly-, for all sliders that change more than lengths."""
    for slider in definition["sliders"]:
        if slider["name"] in FORMS:
            for end, sign in ENDS.items():
                if end == "high" or slider["range"][0] < 0:
                    yield slider["name"] + sign


def wanted(slide, macro, targets):
    """The controls of MakeHuman for a person with this slider at its end."""
    form, end = FORMS[slide[:-1]], "high" if slide[-1] == "+" else "low"
    if "macro" in form:
        macro = {**macro, form["macro"]: form["to" if end == "high" else "from"]}
    targets = dict(targets)
    for name in form.get(end, ()):
        for side in "lr"[:1 + ("*" in name)]:
            one = name.replace("*", side)
            targets[one] = targets.get(one, 0) + form.get("strength", 1)
    return macro, targets


class Slides:
    """The figures of a person at the ends of all sliders, in the rest pose of that person."""

    def __init__(self, maker, posing, macro, targets):
        self.figures, self.bones = {}, {}
        for slide in all_slides(maker.definition):
            figure = maker.figures.points(*wanted(slide, macro, targets))
            other = maker.rest.of(figure)
            places = dict(posing.moved)
            for bone in LOOSE:
                places[bone] = places[LOOSE_IN] + other.moved[bone] - other.moved[LOOSE_IN]
            self.bones[slide] = np.array([places[bone] - posing.moved[bone] for bone in LOOSE]) * posing.scale
            moved = Posing(other.names, other.joints, other.turns, places)
            moved.shift, moved.scale = posing.shift, posing.scale
            self.figures[slide] = figure, moved

    def offsets(self, points, weights, place=lambda figure: figure):
        """`place` puts a mesh on a figure, and `points` is where it is on this person."""
        found = {}
        for slide, (figure, posing) in self.figures.items():
            offsets = posing.move(place(figure), weights) - points
            offsets[np.abs(offsets).max(axis=1) < SMALLEST] = 0.0
            found[slide] = offsets
        return found


def carried(offsets, before, after):
    """The offsets for a mesh that was repaired, from the closest points that it had."""
    closest = np.array([np.linalg.norm(before - point, axis=1).argmin() for point in after])
    return {slide: values[closest] for slide, values in offsets.items()}


def save(path, slides, meshes, names, slots, colors):
    """The points of each mesh as well, so that others find them again in the .glb, and for
    the simple versions which of the parts in `names` each point came from. Each part
    belongs to one of `slots`, which have these `colors`."""
    rows = {"parts": np.array(names), "slots": np.array(slots),
            **{f"colors/{slot}": color for slot, color in colors.items()},
            **{f"bones/{slide}": places for slide, places in slides.bones.items()}}
    for mesh in meshes:
        rows[f"{mesh.name}/points"] = mesh.points.astype("f4")
        if mesh.pieces is not None:
            rows[f"{mesh.name}/pieces"] = mesh.pieces.astype("u1")
        for slide, offsets in mesh.slides.items():
            if np.abs(offsets).max() > SMALLEST:
                rows[f"{mesh.name}/{slide}"] = offsets.astype("f4")
    np.savez_compressed(path, **rows)
