"""How far the four sheets of a skirt point to the front, from the same of the legs. The app
does the same in VWClientCore/Body/SkirtBones.cpp."""
from math import sqrt


def larger(a, b, skirt):
    """The larger of two angles and a little more, without a jump when the other one takes the lead."""
    return (a + b + sqrt((1 + skirt["lead"]) * (a - b) ** 2 + skirt["softness"] ** 2)) / 2


def sheet_angles(thighs, shins, skirt):
    """Angles of the left and the right leg against the hips, in radians, for each sheet in
    the order of the helpers in skeleton.json."""
    front, back = larger(*thighs, skirt), -larger(*(-angle for angle in thighs), skirt)
    return (front, back, min(larger(*shins, skirt), front),
            min(-larger(*(-angle for angle in shins), skirt), back))
