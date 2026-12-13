"""The form of a person: MakeHuman's base mesh with its body controls."""
import itertools
from functools import lru_cache

import numpy as np

from .sources import read_obj

METRES = 0.1
BODY_POINTS = 13380
NEUTRAL = {"gender": 0.5, "age": 0.5, "muscle": 0.5, "weight": 0.5, "height": 0.5, "proportions": 0.5,
           "cup": 0.5, "firmness": 0.5, "african": 1 / 3, "asian": 1 / 3, "caucasian": 1 / 3}


def halves(value, low, middle, high):
    """How much of each name a value between 0 and 1 stands for."""
    if value < 0.5:
        return {low: 1 - 2 * value, middle: 2 * value}
    return {middle: 2 - 2 * value, high: 2 * value - 1}


class Figures:
    def __init__(self, sources):
        self.sources = sources
        self.base, self.groups, self.uvs = read_obj(sources.data / "3dobjs/base.obj")
        self.target = lru_cache(maxsize=None)(sources.target)

    def points(self, macro=None, targets=None):
        """All points in decimetres, helpers included, in the pose of the base mesh."""
        points = self.base.copy()
        for name, amount in itertools.chain(self.macro_targets({**NEUTRAL, **(macro or {})}),
                                            (targets or {}).items()):
            for side in self.sources.sides(name) if abs(amount) > 1e-6 else ():
                indices, offsets = self.target(side)
                points[indices] += offsets * amount
        return points

    def macro_targets(self, macro):
        gender = {"female": 1 - macro["gender"], "male": macro["gender"]}
        age = {"young": 1.0} if macro["age"] <= 0.5 else halves(macro["age"], "", "young", "old")
        muscle = halves(macro["muscle"], "minmuscle", "averagemuscle", "maxmuscle")
        weight = halves(macro["weight"], "minweight", "averageweight", "maxweight")
        races = {race: macro[race] for race in ("african", "asian", "caucasian")}
        for race, sex, years in itertools.product(races, gender, age):
            yield f"macrodetails/{race}-{sex}-{years}", races[race] * gender[sex] * age[years]
        cup = halves(macro["cup"], "mincup", "averagecup", "maxcup")
        firmness = halves(macro["firmness"], "minfirmness", "averagefirmness", "maxfirmness")
        height = halves(macro["height"], "minheight", "", "maxheight")
        shape = halves(macro["proportions"], "uncommonproportions", "", "idealproportions")
        for sex, years, strength, fat in itertools.product(gender, age, muscle, weight):
            amount = gender[sex] * age[years] * muscle[strength] * weight[fat]
            if amount < 1e-6:
                continue
            kind = f"{sex}-{years}-{strength}-{fat}"
            yield f"macrodetails/universal-{kind}", amount
            for name, share in height.items():
                if name:
                    yield f"macrodetails/height/{kind}-{name}", amount * share
            for name, share in shape.items():
                if name:
                    yield f"macrodetails/proportions/{kind}-{name}", amount * share
            for (size, much), (form, firm) in itertools.product(cup.items(), firmness.items()):
                name = f"breast/{kind}-{size}-{form}"
                if much * firm > 1e-6 and self.sources.has_target(name):
                    yield name, amount * much * firm
