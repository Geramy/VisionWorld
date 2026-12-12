"""What the check needs to know about a file: its nodes, meshes and their points."""
import re
from functools import cached_property

from definition import POINT_PREFIX
from glb import BadFile

from .geometry import axis, length, local_matrix, multiply, place

LEVEL = re.compile(r"_LOD(\d)$")
TRIANGLES = 4


class Mesh:
    """A mesh in the file, with all its parts joined."""

    def __init__(self, glb, node):
        self.name, self.skin = node.get("name", "mesh"), node.get("skin")
        mesh = glb.list("meshes")[node["mesh"]]
        self.parts = mesh["primitives"]
        self.shape_names = mesh.get("extras", {}).get("targetNames", [])
        self._glb = glb
        found = LEVEL.search(self.name)
        self.level = int(found[1]) if found else 0

    @cached_property
    def points(self):
        return self._all("POSITION")

    @cached_property
    def normals(self):
        return self._all("NORMAL")

    @cached_property
    def weights(self):
        """For each point {number of the joint: share}."""
        joints, shares = self._all("JOINTS_0"), self._all("WEIGHTS_0")
        return [{joint: share for joint, share in zip(*both) if share > 0} for both in zip(joints, shares)]

    @property
    def triangles(self):
        accessors = self._glb.list("accessors")
        total = 0
        for part in self.parts:
            if part.get("mode", TRIANGLES) == TRIANGLES:
                total += accessors[part["indices"] if "indices" in part else part["attributes"]["POSITION"]]["count"] // 3
        return total

    def has(self, attribute):
        return any(attribute in part["attributes"] for part in self.parts)

    def offsets(self, shape):
        number = self.shape_names.index(shape)
        return [row for part in self.parts
                for row in (self._glb.rows(part["targets"][number]["POSITION"])
                            if "POSITION" in part["targets"][number] else [])]

    def _all(self, attribute):
        return [row for part in self.parts if attribute in part["attributes"]
                for row in self._glb.rows(part["attributes"][attribute])]


class Model:
    def __init__(self, glb, size):
        self.glb, self.size = glb, size
        nodes = glb.list("nodes")
        self.nodes = nodes
        self.parents = {child: number for number, node in enumerate(nodes) for child in node.get("children", [])}
        self.matrices = {}
        for number in range(len(nodes)):
            self._matrix(number, 0)
        self.meshes = [Mesh(glb, node) for node in nodes if "mesh" in node]
        self.skins = glb.list("skins")
        self.joints = {joint for skin in self.skins for joint in skin["joints"]}
        self.bones = {self.name(joint): joint for joint in self.joints}
        self.points = {self.name(number)[len(POINT_PREFIX):]: number for number in range(len(nodes))
                       if self.name(number).startswith(POINT_PREFIX)}

    def mesh(self, name):
        """The detailed mesh with this name, which Blender may have made 'Head.001'."""
        return next((mesh for mesh in self.meshes if mesh.level == 0 and mesh.name.partition(".")[0] == name), None)

    def name(self, node):
        return self.nodes[node].get("name", f"node {node}")

    def position(self, bone):
        return place(self.matrices[self.bones[bone]])

    def parent_bone(self, node):
        """The next node above that is a bone."""
        node = self.parents.get(node)
        while node is not None and node not in self.joints:
            node = self.parents.get(node)
        return None if node is None else self.name(node)

    def scaled(self, node):
        return any(abs(length(axis(self.matrices[node], column)) - 1) > 0.01 for column in range(3))

    def _matrix(self, number, depth):
        if depth > len(self.nodes):
            raise BadFile("The parts of the file hang on each other in a circle. Export it again.")
        if number not in self.matrices:
            own = local_matrix(self.nodes[number])
            parent = self.parents.get(number)
            self.matrices[number] = own if parent is None else multiply(self._matrix(parent, depth + 1), own)
        return self.matrices[number]
