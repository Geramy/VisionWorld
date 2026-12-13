"""Cuts pictures to what is used, sizes them by what can be seen, and shares equal ones."""
import hashlib
import io

import numpy as np
from PIL import Image
from texture_file import write_texture

# Finer pixels than this cannot be told apart from 1 m away. A proposal: it follows from
# about 30 pixels for each degree of view.
FINEST_AT_1_METRE = 0.0006
# PictureLibrary has a shelf for each size from the one to the other.
LARGEST, SMALLEST = 1024, {"color": 128, "slope": 256}
# One size more of a color lies in a file of its own with this after its name, if the source has at
# least so many times as much as LARGEST. The app leaves it on the disk unless somebody wants it.
FINE, FINE_MARK, WORTH_IT = 2 * LARGEST, "-2048", 1.4
# Cuts lie on this grid, so that color and slopes of one part are cut alike.
STEPS = 256


def to_linear(shown):
    return np.where(shown <= 0.04045, shown / 12.92, ((shown + 0.055) / 1.055) ** 2.4)


def stored(pixels, use):
    """The layer that write_texture takes."""
    shown = np.asarray(pixels, np.float32) / 255
    if use == "color":
        return np.dstack([to_linear(shown[..., :3]), shown[..., 3:]])
    return shown[..., :2] * 2 - 1


class Textures:
    def __init__(self, folder):
        self.folder, self.sizes, self.uses, self.fine_bytes = folder, {}, 0, 0
        folder.mkdir(parents=True, exist_ok=True)
        for old in folder.glob("*.ktx"):
            old.unlink()

    def add(self, data, use, low, high, metres, see_through, finish=None):
        """Stores the part of a picture between two (u, v) corners. `metres` is how long
        one whole picture is on the person, divided by how far away it is looked at.
        `finish` may change the pixels, between two corners (u, v).
        Returns the file name and the corners that were really cut."""
        picture = Image.open(io.BytesIO(data)).convert("RGBA" if see_through else "RGB")
        size = np.array(picture.size)
        first = np.maximum(np.floor(low * STEPS) - 1, 0) / STEPS * size
        last = np.minimum(np.ceil(high * STEPS) + 1, STEPS) / STEPS * size
        side = SMALLEST[use]
        while side < LARGEST and (metres * (last - first) / size).max() / side > FINEST_AT_1_METRE:
            side *= 2
        while side > SMALLEST[use] and side / 2 >= (last - first).max():
            side //= 2  # There is nothing finer in the picture.
        pixels = picture.resize((side, side), Image.LANCZOS, box=(*first, *last))
        if finish:
            pixels = Image.fromarray(finish(np.asarray(pixels), first / size, last / size))
        name = hashlib.sha256(pixels.tobytes() + use.encode()).hexdigest()[:16] + ".ktx"
        self.uses += 1
        if name not in self.sizes:
            write_texture(self.folder / name, [stored(pixels, use)], use)
            self.sizes[name] = (self.folder / name).stat().st_size
            is_coarse = (metres * (last - first) / size).max() / side > FINEST_AT_1_METRE
            if use == "color" and is_coarse and (last - first).max() >= LARGEST * WORTH_IT:
                fine = self.folder / name.replace(".ktx", FINE_MARK + ".ktx")
                large = picture.resize((FINE, FINE), Image.LANCZOS, box=(*first, *last))
                write_texture(fine, [stored(large, use)], use, only_largest=True)
                self.fine_bytes += fine.stat().st_size
        return name, first / size, last / size

    def finish(self):
        return sum(self.sizes.values())
