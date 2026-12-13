"""Puts one person together: form, rest pose, clothes, hair and face shapes."""
import re

import numpy as np

from .assets import Material, load_fitted, load_material
from .brows import Brow, painted_brows
from .buttons import round_buttons
from .covering import legs_of
from .drop import hanging
from .figure import BODY_POINTS, Figures
from .flaps import even_weights, lying
from .hanging import hair_weights
from .hems import even_edge, sewn, without_strip
from .lashes import lash_material
from .parts import Part, normals_of, split_at
from .rest_pose import RestPose
from .sewn_on import going_along
from .skin_tone import Areas
from .skinning import limited, load_weights
from .sliding import Slides, carried
from .skirts import HELPERS, middles, skirt_weights
from .softening import below, soft_chest, soft_hem, soft_seat, tips
from .teeth import rows_of_teeth

LOWER_MOUTH = ((13380, 13606), (14992, 15060))  # The tongue and the lower teeth.
# Friendlier than MakeHuman's own rest, which looks stern.
RELAXED = {"mouth/mouth-angles-up": 0.5, "faceunits/mouthSmileLeft": 0.16, "faceunits/mouthSmileRight": 0.16,
           "eyebrows/eyebrows-trans-up": 0.3, "eyebrows/eyebrows-angle-up": 0.2}
# Some face units are so strong that they crease, others hardly show. Judged by eye.
STRENGTHS = {"mouthSmile": 0.7, "browDown": 1.4, "noseSneer": 1.6, "cheekSquint": 1.5, "mouthStretch": 1.3,
             "mouthDimple": 1.4}
# What cast.json may ask for, for a piece of clothing.
REPAIRS = ("buttons", "hems", "sewn", "flaps", "even", "hangs", "seat", "chest")
SMALLEST_MOVE = 0.00005  # Metres; smaller ones cannot be seen.
SKIN = Material(color=(0.8, 0.6, 0.5))


class Maker:
    def __init__(self, sources, definition):
        self.sources, self.definition = sources, definition
        self.figures = Figures(sources)
        self.names = list(definition.bones)
        self.weights = load_weights(sources, self.names, len(self.figures.base))
        self.rest = RestPose(sources, definition["bones"])
        self.ring = [point["point"] for point in definition["neckSeam"]["points"]]
        for point in definition["neckSeam"]["points"]:
            row = np.zeros(len(self.names))
            for bone, share in point["weights"].items():
                row[self.names.index(bone)] = share
            self.weights[point["point"]] = row

    def make(self, person):
        return Person(self, person)

    def standard(self, **more):
        """The body that the positions in skeleton.json were measured on."""
        return Person(self, {"plain": True, "height": self.definition["height"], "eyes": "brownlight",
                             "iris": (0.5, 0.36, 0.25), **more})


class Person:
    def __init__(self, maker, wishes):
        self.maker, self.wishes = maker, wishes
        rest = {} if wishes.get("plain") else RELAXED
        self.figure = maker.figures.points(wishes.get("macro"), {**rest, **wishes.get("targets", {})})
        skin = slice(0, BODY_POINTS)
        self.posing = maker.rest.of(self.figure)
        self.posing.stand(self.figure[skin], maker.weights[skin], 1.0)
        top = self.posing.move(self.figure[skin], maker.weights[skin])[:, 1].max()
        self.posing.scale = wishes["height"] / top
        self.bones, self.names = self.posing.bones(), list(maker.names)
        self.slides = Slides(maker, self.posing, wishes.get("macro") or {}, {**rest, **wishes.get("targets", {})})
        self.shaped = {name: self._shaped(name) for name in maker.definition.shapes}
        self.parts = []
        self.tips = ()
        hidden = self._add_worn()
        hidden[maker.ring] = False  # Head and body always meet.
        self._add_skin(hidden)
        if "skirts" in wishes:
            self._hang_skirts()

    def _hang_skirts(self):
        self.bones |= middles(self.bones)
        self.names += HELPERS
        for part in self.parts:
            part.weights = np.hstack([part.weights, np.zeros((len(part.points), len(HELPERS)))])
            if part.name in self.wishes["skirts"]:
                part.weights = skirt_weights(self, part.points, part.weights)

    def skin(self):
        """All points of the skin in the rest pose."""
        return self.posing.move(self.figure[:BODY_POINTS], self.maker.weights[:BODY_POINTS])

    def _shaped(self, name):
        points = self.figure.copy()
        indices, offsets = self.maker.sources.target(f"faceunits/{name}")
        points[indices] += offsets * STRENGTHS.get(re.sub("(Left|Right)$", "", name), 1.0)
        return points

    def _add_skin(self, hidden):
        maker, name = self.maker, self.wishes.get("skin")
        points = self.posing.move(self.figure, maker.weights)[:BODY_POINTS]
        faces = maker.figures.groups["body"]
        normals = normals_of(points, faces)
        head, body = split_at(faces, maker.ring, maker.definition.landmarks["head_top"]["point"])
        material = load_material(next(maker.sources.asset("skins", name).glob("*.mhmat"))) if name else SKIN
        if name:
            material.areas = Areas.of(faces, maker.figures.uvs, maker.names, maker.weights[:BODY_POINTS])
            material.lids = self.wishes.get("lids", 0.0)
        shapes = {}
        for shape, shaped in self.shaped.items():
            shapes[shape] = self.posing.move(shaped, maker.weights)[:BODY_POINTS] - points
            shapes[shape][maker.ring] = 0.0
            shapes[shape][np.abs(shapes[shape]).max(axis=1) < SMALLEST_MOVE] = 0.0
        slides = self.slides.offsets(points, maker.weights[:BODY_POINTS], lambda figure: figure[:BODY_POINTS])
        body = [face for face in body if not all(hidden[point] for point, _ in face)]
        numbers = np.arange(BODY_POINTS)
        for title, part, part_shapes in (("Head", head, shapes), ("Body", body, {})):
            if part:
                self.parts.append(Part(title, points, normals, part, maker.figures.uvs, maker.weights[:BODY_POINTS],
                                       material, part_shapes, slides, numbers).without_unused())

    def _add_worn(self):
        hidden = np.zeros(BODY_POINTS, bool)
        wishes = self.wishes
        self._add("Eyes", "eyes", "high-poly", wishes["eyes"])
        self.parts[-1].material.iris = wishes.get("iris")
        self._add("Teeth", "teeth", wishes.get("teeth", "teeth_base"))
        self._add("Tongue", "tongue", "tongue01")
        self._add("Brows", "eyebrows", wishes.get("eyebrows") or wishes.get("brows"), shapes=True)
        self._add("Lashes", "eyelashes", wishes.get("eyelashes"), shapes=True)
        self._add("Hair", "hair", wishes.get("hair"))
        self._add("Hat", "clothes", wishes.get("hat"))
        self._add("Glasses", "clothes", wishes.get("glasses"))
        self._add("Sandals", "clothes", wishes.get("sandals"))  # They cover no skin.
        self._add("Beard", "clothes", wishes.get("beard"), shapes=True)
        for number, piece in enumerate(wishes.get("clothes", [])):
            fitted = self._add(f"Clothes{number}", "clothes", piece)
            under = fitted.hidden[fitted.hidden < BODY_POINTS]
            if f"Clothes{number}" in wishes.get("skirts", ()):
                # A skirt lifts at every step, and covering.py knows how much of the legs may go.
                under = under[self.maker.weights[under][:, legs_of(self.maker.names)].sum(axis=1) < 0.5]
            hidden[under] = True
        if self.tips:
            hidden |= below(self.tips, self.skin())
        return hidden

    def _add(self, title, kind, name, material=None, shapes=False):
        if not name:
            return None
        if title == "Brows" and "brows" in self.wishes:
            skin = self.maker.figures.groups["body"]
            normals = normals_of(self.figure[:BODY_POINTS], skin)
            fitted, look = painted_brows(Brow(**self.wishes["brows"]), normals, skin, self.maker.figures.uvs)
        else:
            name, _, variant = name.partition(":")
            folder = self.maker.sources.asset(kind, name)
            fitted = load_fitted(folder)
            look = load_material(self._look_file(folder, kind, name, variant, material))
        if title == "Lashes":
            look = lash_material(fitted, fitted.place(self.figure), self.wishes.get("lashes", 1.0))
        weights = limited(self._weights(title, fitted))
        if title == "Hair":
            weights = hair_weights(self, self.posing.move(fitted.place(self.figure), weights), weights)
        points = self.posing.move(fitted.place(self.figure), weights)
        if title == "Teeth":
            rows = rows_of_teeth(points, self.maker.names)
            rows.slides = carried(self.slides.offsets(points, weights, fitted.place), points, rows.points)
            self.parts.append(rows)
            return None
        if title in ("Hair", "Beard", "Brows", "Lashes"):
            look.see_through = True
        look.paint = self.wishes.get("paints", {}).get(title)
        look.contrast = self.wishes.get("contrasts", {}).get(title, look.contrast)
        look.repeat = self.wishes.get("flared", {}).get(title)
        moved = {}
        for shape, shaped in self.shaped.items():
            if shapes or (title == "Tongue" and shape == "tongueOut"):
                moved[shape] = self.posing.move(fitted.place(shaped), weights) - points
        slides, fresh = self.slides.offsets(points, weights, fitted.place), points
        faces, repairs = fitted.faces, [kind for kind in REPAIRS if title in self.wishes.get(kind, ())]
        if "chest" in repairs:
            self.tips = tips(points, faces, self.bones["chest"][1])
            points, slides = soft_chest(points, faces, slides, self.tips)
            fresh = points
        if "buttons" in repairs:
            points, weights, faces = round_buttons(points, weights, faces)
        if "hems" in repairs:
            faces = without_strip(points, faces)
            points = even_edge(points, faces)
            weights = limited(soft_hem(points, weights, faces))
        if "sewn" in repairs:
            points, weights, faces = sewn(points, weights, faces)
        if "flaps" in repairs:
            weights = limited(lying(points, weights, faces))
        if "even" in repairs:
            weights = limited(even_weights(points, weights, faces))
        if "hangs" in repairs:
            weights = limited(even_weights(points, weights, faces, in_front=True))
            weights = hanging(points, weights, faces, self._thighs(), self.maker.names.index("hips"))
            weights = going_along(points, weights, faces)
        if "seat" in repairs:
            weights = limited(soft_seat(points, weights, faces, *self._thighs()))
        part = Part(title, points, normals_of(points, faces), faces, fitted.uvs, weights, look, moved,
                    carried(slides, fresh, points) if repairs else slides)
        self.parts.append(part.without_unused() if repairs else part)
        return fitted

    def _thighs(self):
        return [self.maker.names.index(f"{side}UpperLeg") for side in ("left", "right")]

    def _look_file(self, folder, kind, name, variant, material):
        if material:
            return self.maker.sources.asset(kind, "materials") / f"{material}.mhmat"
        if variant:
            return sorted(self.maker.sources.packs.glob(f"*/files/{kind}/{name}/{variant}/*.mhmat"))[0]
        return sorted(folder.glob("*.mhmat"))[0]

    def _weights(self, title, fitted):
        names = self.maker.names
        if title == "Eyes":
            left = fitted.place(self.figure)[:, 0] > 0
            return np.array([[side == name for name in names] for side in
                             np.where(left, "leftEye", "rightEye")], float)
        if title in ("Teeth", "Tongue"):
            first = fitted.references[:, 0]
            lower = np.any([(first >= low) & (first < high) for low, high in LOWER_MOUTH], axis=0)
            return np.array([[bone == name for name in names] for bone in np.where(lower, "jaw", "head")], float)
        return fitted.weights(self.maker.weights)
