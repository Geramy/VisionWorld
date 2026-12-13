"""Reads skeleton.json, the only place where the skeleton is written down."""
import json
from pathlib import Path

FILE = Path(__file__).with_name("skeleton.json")
# In files, so that a point and a bone may share a name such as "neck".
POINT_PREFIX = "point_"


class Definition:
    def __init__(self, path=FILE):
        self.data = json.loads(Path(path).read_text(encoding="utf-8"))
        self.bones = {bone["name"]: bone for bone in self.data["bones"]}
        self.points = {point["name"]: point for point in self.data["points"]}
        self.shapes = [shape["name"] for shape in self.data["faceShapes"]]
        self.joint_shapes = [shape["name"] for shape in self.data["jointShapes"]]
        self.landmarks = {mark["name"]: mark for mark in self.data["landmarks"]}

    def __getitem__(self, key):
        return self.data[key]

    def drawn(self, found):
        """The names of all bones, and of the helpers if a person has them."""
        return [*self.bones, *(helper["name"] for helper in self["helpers"] if helper["name"] in found)]

    def position(self, bone):
        return self.bones[bone]["position"]

    def ancestors(self, bone):
        """From the parent up to the hips."""
        found = []
        while (bone := self.bones[bone]["parent"]) is not None:
            found.append(bone)
        return found

    def drives(self, shape):
        return [drive for drive in self.data["drives"] if drive["shape"] == shape]

    def levels(self):
        """The versions for each distance, with the names of the bones and shapes they use. One with
        `like` is a step between two others and has everything but its triangles from the one named."""
        levels = {level["name"]: level for level in self.data["budgets"]["levels"]}
        for level in levels.values():
            level = {**levels[level.get("like", level["name"])], "like": level["name"], **level}
            every_bone = level["bones"] == len(self.bones)
            every_shape = level["shapes"] == len(self.shapes)
            yield {**level, "boneNames": list(self.bones) if every_bone else level["boneNames"],
                   "shapeNames": list(self.shapes) if every_shape else level["shapeNames"]}
