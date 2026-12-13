"""Smaller copies of the pictures on skin, clothes and hair. Runs inside Blender."""
import bpy
import numpy as np

from .flared import repainted
from .skin_tone import evened, past_edges, with_light_lids

SIZES = {"Head": 2048, "Body": 2048, "Eyes": 512, "Teeth": 256, "Tongue": 256, "Brows": 512, "Lashes": 512,
         "Hair": 1024, "Beard": 512}
CLOTHES_SIZE = 2048
HAIR_SLOPES = 0.45  # As they are, strands look like grooves in wood from close by.


class Pictures:
    def __init__(self, folder):
        folder.mkdir(parents=True, exist_ok=True)
        self.folder = folder
        self.made = {}

    def color(self, part):
        if part.material.pixels is not None:
            self.made[part.name] = self.keep(f"{part.name}-color", part.material.pixels, part.material.see_through)
            return self.made[part.name]
        picture = self._copy(part.material.color_file, SIZES.get(part.name, CLOTHES_SIZE),
                             part.material.see_through, "color", part)
        self.made[part.name] = picture
        if picture and part.material.paint:
            pixels = pixels_of(picture)
            light = pixels[:, :, :3] @ np.array([0.3, 0.6, 0.1], np.float32)
            solid = pixels[:, :, 3] > 0.5
            light = np.clip(light / light[solid].mean(), 0, 2.2) ** part.material.contrast
            pixels[:, :, :3] = light[:, :, None] * np.array(part.material.paint, np.float32)
            save_pixels(picture, pixels)
        if areas := part.material.areas:
            pixels = pixels_of(picture)
            legs, trunk, skin = (drawn(areas.faces, areas.uvs, amounts, pixels.shape[:2])
                                 for amounts in (areas.legs, areas.trunk, np.ones(len(areas.legs))))
            pixels[:, :, :3] = evened(pixels[:, :, :3], past_edges(legs, skin), trunk)
            if part.material.lids:
                pixels[:, :, :3] = with_light_lids(pixels[:, :, :3], part.material.lids)
            save_pixels(picture, pixels)
        if part.material.iris:
            pixels = pixels_of(picture)
            most, least = pixels[:, :, :3].max(axis=2), pixels[:, :, :3].min(axis=2)
            colored = np.clip((most - least) / np.maximum(most, 0.01) * 4 - 1, 0, 1)[:, :, None]
            pixels[:, :, :3] *= 1 - colored * (1 - np.array(part.material.iris, np.float32))
            save_pixels(picture, pixels)
        return picture

    def shade(self, picture, part, amounts, color, grain=0.0):
        """Paints `color` over the skin, as much as `amounts` says for each point.
        `grain` breaks it up like short hair."""
        pixels = pixels_of(picture)
        high, wide = pixels.shape[:2]
        mask = drawn(part.faces, part.uvs, amounts, (high, wide))
        mask *= 1 - grain * np.random.default_rng(1).random(mask.shape, np.float32)
        mask = mask[:, :, None] * 0.75
        pixels[:, :, :3] = pixels[:, :, :3] * (1 - mask) + np.array(color, np.float32) * mask
        save_pixels(picture, pixels)

    def normal(self, part):
        size = SIZES.get(part.name, CLOTHES_SIZE) // (1 if part.material.relief_full else 2)
        picture = self._copy(part.material.normal_file, size, False, "normal", part)
        if picture and part.name == "Hair":
            pixels = pixels_of(picture)
            pixels[:, :, :2] = 0.5 + (pixels[:, :, :2] - 0.5) * HAIR_SLOPES
            save_pixels(picture, pixels)
        return picture

    def keep(self, name, pixels, see_through=True):
        """Saves rows of pixels as a new picture."""
        picture = bpy.data.images.new(name, pixels.shape[1], pixels.shape[0], alpha=see_through)
        picture.filepath_raw = str(self.folder / f"{name}.png")
        picture.file_format = "PNG"
        save_pixels(picture, pixels)
        return bpy.data.images.load(str(self.folder / f"{name}.png"))

    def _copy(self, file, size, see_through, kind, part):
        if not file:
            return None
        picture = bpy.data.images.load(str(file))
        if part.material.repeat and kind == "color":
            picture.pixels.foreach_set(repainted(pixels_of(picture), part, part.material.repeat).ravel())
        if picture.size[0] > size or picture.size[1] > size:
            largest = max(picture.size)
            picture.scale(max(1, picture.size[0] * size // largest), max(1, picture.size[1] * size // largest))
        picture.file_format = "PNG" if see_through else "JPEG"
        path = self.folder / f"{part.name}-{kind}.{'png' if see_through else 'jpg'}"
        picture.save(filepath=str(path), quality=85)
        return bpy.data.images.load(str(path))


def pixels_of(picture):
    pixels = np.empty(len(picture.pixels), np.float32)
    picture.pixels.foreach_get(pixels)
    return pixels.reshape(picture.size[1], picture.size[0], 4)


def save_pixels(picture, pixels):
    picture.pixels.foreach_set(np.clip(pixels, 0, 1).ravel())
    picture.save()


def average(picture):
    """The usual color of what is solid in a picture."""
    pixels = pixels_of(picture)
    return pixels[pixels[:, :, 3] > 0.6][:, :3].mean(axis=0)


def drawn(faces, uvs, amounts, size):
    """A picture of what `amounts` says for each point."""
    mask = np.zeros(size, np.float32)
    for face in faces:
        for corners in ((0, 1, 2), (0, 2, 3)):
            points = [face[corner] for corner in corners]
            values = amounts[[point for point, _ in points]]
            if values.max() > 0:
                fill(mask, uvs[[uv for _, uv in points]] * size[::-1], values)
    return mask


def fill(mask, corners, values):
    """Draws a triangle whose corners have these values."""
    low = np.maximum(np.floor(corners.min(axis=0)).astype(int) - 1, 0)
    top = np.minimum(np.ceil(corners.max(axis=0)).astype(int) + 2, mask.shape[::-1])
    if (top <= low).any():
        return
    x, y = np.meshgrid(np.arange(low[0], top[0]) + 0.5, np.arange(low[1], top[1]) + 0.5)
    (ax, ay), (bx, by), (cx, cy) = corners
    area = (bx - ax) * (cy - ay) - (cx - ax) * (by - ay)
    if abs(area) < 1e-9:
        return
    b = ((x - ax) * (cy - ay) - (cx - ax) * (y - ay)) / area
    c = ((bx - ax) * (y - ay) - (x - ax) * (by - ay)) / area
    a = 1 - b - c
    # A little over the edge, so that no seams stay between triangles.
    inside = (a > -0.1) & (b > -0.1) & (c > -0.1)
    part = mask[low[1]:top[1], low[0]:top[0]]
    part[inside] = np.maximum(part[inside], np.clip((a * values[0] + b * values[1] + c * values[2])[inside], 0, 1))
