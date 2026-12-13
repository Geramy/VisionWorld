"""All pieces of the wardrobe: how each is cut, of which cloth, and in which colors."""
from dataclasses import dataclass, field

import numpy as np

from . import button_shirt, chinos, flip_flops, sleeveless, sun_hat, sunglasses, swim_shorts, swimwear, t_shirt
from .collar import Collar
from .draping import Cloth
from .fabric import jersey, lycra, plain, twill
from .garment import sewn_shorts
from .prints import palms, stripes
from .shirt import sewn_shirt
from .shirt_cut import ShirtCut
from .tiles import button_tile, cord_tile, loop_tile
from .trousers import Cut
from .wrapped import Wrap, sewn_swimwear


def trunk_and_legs(form):
    return ~form.is_arm


def whole_body(form):
    return np.full(len(form.points), True)


@dataclass
class Piece:
    title: str
    body: str  # The figure it is cut for. It fits all others as well.
    sew: object  # (dress form, cut, cloth) -> points and panels after it fell
    cut: object
    style: object  # The module that draws the seams and adds the buttons.
    cloth: Cloth
    fabric: object
    dye: object  # A color, or a print.
    thread: tuple
    tiles: dict = field(default_factory=dict)
    held_by: object = trunk_and_legs  # dress form -> the points of the skin that it moves with
    lies_on_skin: bool = False


SAND, SAND_THREAD, HORN = (0.74, 0.65, 0.51), (0.83, 0.75, 0.61), (0.33, 0.23, 0.15)
WHITE = (0.88, 0.87, 0.845)
STRAW, COAL = (0.80, 0.66, 0.48), (0.12, 0.13, 0.15)
SEA, LAGOON, FOAM = (0.10, 0.24, 0.38), (0.20, 0.47, 0.52), (0.86, 0.90, 0.86)
NIGHT, LEAVES = (0.11, 0.17, 0.25), ((0.21, 0.42, 0.36), (0.34, 0.55, 0.42), (0.82, 0.52, 0.36), (0.16, 0.33, 0.38))
CORAL, BLUSH = (0.84, 0.40, 0.33), ((0.95, 0.70, 0.55), (0.97, 0.86, 0.72), (0.72, 0.26, 0.28), (0.36, 0.52, 0.48))
MEADOW = (0.36, 0.56, 0.50), (0.90, 0.62, 0.42), (0.56, 0.70, 0.56), (0.24, 0.42, 0.48)

COTTON, THIN = Cloth(), Cloth(larger=0.012, bend=0.85, fold=0.75)
KNIT = Cloth(larger=0.012, seconds=2.6, shear=0.94, bend=0.92, fold=0.9, slide=0.45, sway=5)

LIGHT = Cloth(larger=0.01, seconds=2.8, shear=0.94, bend=0.92, fold=0.88, slide=0.5, sway=2.5)
LINEN = Cloth(larger=0.012, seconds=2.6, bend=0.9, fold=0.85, slide=0.45, sway=5)


def chino_shorts(body, cut):
    return Piece(f"Chino shorts for a {body}", body, sewn_shorts, cut, chinos, COTTON, twill, SAND, SAND_THREAD,
                 {"button": button_tile(HORN, SAND_THREAD), "loop": loop_tile(twill, SAND, SAND_THREAD)})


def swimming_shorts(title, body, cut, dye, thread):
    return Piece(title, body, sewn_shorts, cut, swim_shorts, THIN, plain, dye, thread, {"cord": cord_tile(WHITE)})


def tee(title, body, cut):
    return Piece(title, body, sewn_shirt, cut, t_shirt, KNIT, jersey, WHITE, (0.97, 0.96, 0.94), held_by=whole_body)


def tank_top(title, body, cut, dye):
    return Piece(title, body, sewn_shirt, cut, sleeveless, KNIT, jersey, dye, WHITE, held_by=whole_body)


def summer_dress(title, dye, thread=WHITE):
    return Piece(title, "woman", sewn_shirt, DRESS, sleeveless, LIGHT, plain, dye, thread, held_by=whole_body)


def swimming(title, wraps, dye, thread=WHITE):
    return Piece(title, "woman", sewn_swimwear, wraps, swimwear, None, lycra, dye, thread, lies_on_skin=True)


def beach_shirt(title, body, cut, dye, button, thread=(0.9, 0.9, 0.86)):
    return Piece(title, body, button_shirt.sewn, cut, button_shirt, LINEN, plain, dye, thread,
                 {"button": button_tile(button, thread, button_shirt.BUTTON)}, held_by=whole_body)


def flip_flop(title, body, bed, edge, strap):
    return Piece(title, body, flip_flops.assembled, flip_flops.FlipFlop(), flip_flops, None, None, None, None,
                 {"sole": flip_flops.sole_tile(bed, edge), "strap": flip_flops.strap_tile(strap)})


def straw_hat(title, cut, straw, ribbon):
    return Piece(title, "woman", sun_hat.assembled, cut, sun_hat, None, None, None, None,
                 {"straw": sun_hat.straw_tile(straw), "ribbon": sun_hat.ribbon_tile(ribbon)},
                 held_by=sun_hat.of_the_head)


def dark_glasses(title, cut, frame, top, low):
    return Piece(title, "man", sunglasses.assembled, cut, sunglasses, None, None, None, None,
                 {"frame": sunglasses.frame_tile(frame), "lens": sunglasses.lens_tile(top, low)},
                 held_by=sun_hat.of_the_head)


def palm_print(ground, colors):
    def dye(places, chance):
        return palms(places, ground, colors, chance)

    return dye


def striped(colors, widths):
    return lambda places, chance: stripes(places, colors, widths)


MANS_SWIM = Cut(0.215, 0.13, 0.036, flare=0.018, ease=0.011)
WOMANS_SWIM = Cut(0.225, 0.05, 0.036, flare=0.014, ease=0.01)
WOMANS_TEE = ShirtCut(0.5, sleeve=0.15, sleeve_ease=1.4, cuff=1.25, ease=0.1, waist_ease=0.13, neck_width=0.052,
                      neck_drop=0.07, rib=0.95, tucked=0.24)
MANS_TEE = ShirtCut(0.61, sleeve=0.215, sleeve_ease=1.42, cuff=1.25, ease=0.15, neck_width=0.062, neck_drop=0.062,
                    rib=0.95)
MANS_SHIRT = ShirtCut(0.66, sleeve=0.23, sleeve_ease=1.5, cuff=1.4, ease=0.17, hem_ease=0.12, neck_width=0.046,
                      neck_drop=0.125, neck_curve=1.0, rib=0.92, collar=Collar(), vent=0.1)

WOMANS_TANK = ShirtCut(0.5, sleeve=None, ease=0.06, waist_ease=0.11, neck_width=0.062, neck_drop=0.125,
                       neck_drop_back=0.06, shoulder=0.5, rib=0.95, tucked=0.24)
MANS_TANK = ShirtCut(0.61, sleeve=None, ease=0.12, neck_width=0.066, neck_drop=0.115, neck_drop_back=0.05,
                     shoulder=0.52, rib=0.95)
DRESS = ShirtCut(0.79, sleeve=None, ease=0.07, waist_ease=0.1, flare=1.6, neck_width=0.068, neck_drop=0.13,
                 neck_drop_back=0.08, shoulder=0.4, rib=0.95)

SWIMSUIT = [Wrap(front=((0, -0.005), (32, 0.055), (62, 0.0), (90, -0.035)),
                 back=((0, -0.08), (30, -0.02), (55, -0.03), (90, -0.035)), leg=0.14, strap=(32, 30))]
BIKINI = [Wrap(front=((0, -0.03), (30, 0.035), (60, -0.02), (90, -0.07)), back=((0, -0.075), (90, -0.07)),
               low=((0, -0.135), (45, -0.15), (90, -0.115)), strap=(30, 28), wide=0.009),
          Wrap(front=((0, 0.135), (90, 0.165)), back=((0, 0.16), (90, 0.165)), from_crotch=True, leg=0.12)]

PIECES = {
    "chino_shorts_woman": chino_shorts("woman", Cut(0.262, 0.075, flare=0.006)),
    "chino_shorts_man": chino_shorts("man", Cut(0.235, 0.2, flare=0.012)),
    "swim_shorts_palms": swimming_shorts(
        "Swim shorts with palm leaves", "man", MANS_SWIM, palm_print(NIGHT, LEAVES), FOAM),
    "swim_shorts_stripes": swimming_shorts(
        "Striped swim shorts", "man", MANS_SWIM,
        striped((SEA, FOAM, LAGOON, FOAM), (0.034, 0.006, 0.018, 0.006)), FOAM),
    "beach_shorts_palms": swimming_shorts(
        "Beach shorts with palm leaves", "woman", WOMANS_SWIM, palm_print(CORAL, BLUSH), WHITE),
    "beach_shorts_stripes": swimming_shorts(
        "Striped beach shorts", "woman", WOMANS_SWIM, striped((WHITE, LAGOON), (0.013, 0.007)), WHITE),
    "tee_woman": tee("T-shirt for a woman", "woman", WOMANS_TEE),
    "tee_man": tee("T-shirt for a man", "man", MANS_TEE),
    "tank_top_woman": tank_top("Tank top for a woman", "woman", WOMANS_TANK, WHITE),
    "tank_top_man": tank_top("Tank top for a man", "man", MANS_TANK, WHITE),
    "summer_dress_palms": summer_dress("Summer dress with palm leaves", palm_print(FOAM, MEADOW)),
    "summer_dress_stripes": summer_dress("Striped summer dress", striped((WHITE, SEA), (0.016, 0.005))),
    "beach_shirt_palms": beach_shirt(
        "Beach shirt with palm leaves", "man", MANS_SHIRT, palm_print(NIGHT, LEAVES), HORN),
    "linen_shirt_man": beach_shirt("Linen shirt for a man", "man", MANS_SHIRT, (0.78, 0.84, 0.86), (0.9, 0.88, 0.82)),
    "swimsuit": swimming("Swimsuit", SWIMSUIT, (0.10, 0.20, 0.30)),
    "bikini": swimming("Bikini", BIKINI, striped((CORAL, WHITE), (0.02, 0.006))),
    "sun_hat": straw_hat("Sun hat", sun_hat.SunHat(), (0.86, 0.74, 0.54), (0.16, 0.20, 0.28)),
    "sunglasses": dark_glasses("Sunglasses", sunglasses.Sunglasses(), COAL, (0.05, 0.06, 0.07), (0.2, 0.19, 0.18)),
    "flip_flops_woman": flip_flop("Flip-flops for a woman", "woman", STRAW, WHITE, (0.78, 0.36, 0.30)),
    "flip_flops_man": flip_flop("Flip-flops for a man", "man", (0.16, 0.20, 0.26), (0.75, 0.73, 0.68), COAL),
}
