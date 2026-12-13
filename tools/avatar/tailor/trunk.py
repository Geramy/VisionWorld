"""Where the skin is around the trunk, for cloth that lies on it."""
import numpy as np

from .measures import measured

FAR = 0.45  # Looks from so far away.
BELLY = 0.075  # From so far over the crotch cloth turns under the body.


class Trunk:
    """Finds the skin in all directions around the trunk."""

    def __init__(self, form):
        self.form, self.size = form, measured(form, 0.05)
        middle = (np.abs(form.points[:, 0]) < 0.006) & ~form.is_arm & (form.points[:, 1] > -0.2)
        self.crotch, self.pit = form.points[middle, 1].min(), self.size.pit[1]
        self.soft = form.rounded(self.pit)
        trunk = form.points[~form.is_arm]
        self.skin, self.tree = self.soft.tree(self._faces()), form.near(trunk)
        heights = np.arange(self.crotch + 0.02, self.pit + 0.12, 0.01)
        near = [trunk[(np.abs(trunk[:, 1] - high) < 0.012) & (np.abs(trunk[:, 0]) < 0.08), 2] for high in heights]
        self.middle = heights, np.array([(depth.min() + depth.max()) / 2 for depth in near])

    def _faces(self):
        return [face for face in self.form.faces if not self.form.is_arm[face].any()]

    def left(self, centre, way):
        """The skin that somebody meets who goes away from the centre. From outside the legs
        would be in the way."""
        hit = self.skin.ray_cast(centre.tolist(), way.tolist(), FAR)[0]
        return centre if hit is None else np.array(hit)

    def seen(self, centre, way):
        """The skin that somebody meets who comes towards the centre from outside."""
        hit = self.skin.ray_cast((centre + way * FAR).tolist(), (-way).tolist(), FAR)[0]
        return centre if hit is None else np.array(hit)

    def ring(self, heights, angles, look=None):
        """Points at these heights and angles (one of each for every point)."""
        found = []
        for high, angle in zip(heights, np.radians(angles)):
            centre = np.array([0, high, np.interp(high, *self.middle)])
            found.append((look or self.seen)(centre, np.array([np.sin(angle), 0, np.cos(angle)])))
        return np.array(found)

    def under(self, turn, angles):
        """Points on a row that goes around under the body. `turn` is 0 in front, 180 behind."""
        high = self.crotch + BELLY
        centre, turn = np.array([0, high, np.interp(high, *self.middle)]), np.radians(turn)
        ahead = np.array([0, -np.sin(turn), np.cos(turn)])
        deep, found = np.linalg.norm(self.left(centre, ahead) - centre), []
        for angle in np.radians(angles):
            way = np.sin(angle) * np.array([1.0, 0, 0]) + np.cos(angle) * ahead
            place = self.left(centre, way) - centre
            # Not down into the legs: straight across from one to the other.
            found.append(centre + way * min(np.linalg.norm(place), deep / np.cos(angle)))
        return np.array(found)
