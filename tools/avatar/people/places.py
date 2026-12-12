"""Where the attachment points lie on a person."""
import numpy as np

# A point on the skin follows this many of the closest points of the mesh.
NEAREST = 4


class Places:
    """Knows the points of the standard body, and finds them again on any other."""

    def __init__(self, definition, standard):
        self.definition = definition
        self.skin, self.bones = standard.skin(), standard.bones

    def on(self, person):
        skin, found = person.skin(), {}
        size = person.wishes["height"] / self.definition["height"]
        for point in self.definition["points"]:
            place = np.array(point["position"])
            if point["follows"] == "skin":
                nearest = np.argsort(np.linalg.norm(self.skin - place, axis=1))[:NEAREST]
                found[point["name"]] = skin[nearest].mean(axis=0) + (place - self.skin[nearest].mean(axis=0)) * size
            else:
                found[point["name"]] = person.bones[point["parent"]] + self._from_bone(point, person)
        return found

    def _from_bone(self, point, person):
        """Longer bones carry their points further out."""
        name = point["parent"]
        away = np.array(point["position"]) - self.bones[name]
        child = next((bone["name"] for bone in self.definition["bones"] if bone["parent"] == name), None)
        if child is None:
            child, name = name, self.definition.bones[name]["parent"]
        usual = np.linalg.norm(self.bones[child] - self.bones[name])
        return away * np.linalg.norm(person.bones[child] - person.bones[name]) / usual

