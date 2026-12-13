"""Pictures as numbers: rows from the top, red, green, blue and alpha from 0 to 1. Runs inside Blender."""
import bpy
import numpy as np


def read(path):
    image = bpy.data.images.load(str(path))
    image.colorspace_settings.name = "Non-Color"
    wide, high = image.size
    numbers = np.empty(wide * high * 4, np.float32)
    image.pixels.foreach_get(numbers)
    bpy.data.images.remove(image)
    return numbers.reshape(high, wide, 4)[::-1].copy()


def write(path, picture, has_alpha=True):
    high, wide, _ = picture.shape
    image = bpy.data.images.new("Out", wide, high, alpha=has_alpha)
    image.colorspace_settings.name = "Non-Color"
    image.pixels.foreach_set(np.ascontiguousarray(picture[::-1], np.float32).ravel())
    settings = bpy.context.scene.render.image_settings
    settings.file_format, settings.color_mode = "PNG", "RGBA" if has_alpha else "RGB"
    settings.color_depth, settings.compression = "8", 100
    image.file_format = "PNG"
    path.parent.mkdir(parents=True, exist_ok=True)
    image.save(filepath=str(path))
    bpy.data.images.remove(image)


def over(front, back):
    """Puts one picture on another; the colours are not multiplied with alpha."""
    a, b = front[..., 3:], back[..., 3:]
    alpha = a + b * (1 - a)
    colour = (front[..., :3] * a + back[..., :3] * b * (1 - a)) / np.maximum(alpha, 1e-6)
    return np.concatenate([colour, alpha], axis=2)


def places(size):
    """How far each point is from the middle: right, down, distance. 1 is the edge."""
    line = (np.arange(size) + 0.5) / size * 2 - 1
    right, down = np.meshgrid(line, line)
    return right, down, np.hypot(right, down)


def sky(size):
    """Deep blue above and a warm horizon below, with a soft light behind the planet."""
    right, down, _ = places(size)
    stops = [(-1.0, (0.06, 0.13, 0.42)), (-0.3, (0.13, 0.38, 0.78)), (0.3, (0.38, 0.68, 0.95)),
             (0.7, (0.78, 0.82, 0.97)), (1.0, (1.0, 0.82, 0.76))]
    at = [stop for stop, _ in stops]
    colour = np.stack([np.interp(down, at, [c[i] for _, c in stops]) for i in range(3)], axis=2)
    glow = np.exp(-((right + 0.25) ** 2 + (down + 0.2) ** 2) / 0.55)[..., None] * 0.30
    colour = colour + (1 - colour) * glow
    # Keeps the soft colours from showing steps.
    colour += np.random.default_rng(1).uniform(-0.5, 0.5, colour.shape) / 255
    return np.concatenate([colour, np.ones((size, size, 1))], axis=2).clip(0, 1)


def air(planet):
    """The thin shine of air around the planet."""
    size = planet.shape[0]
    _, _, far = places(size)
    solid = planet[..., 3] > 0.5
    edge = np.sqrt(solid.mean() * 4 / np.pi)
    outside = np.clip((far - edge * 0.97) / 0.16, 0, 1)
    shine = np.zeros_like(planet)
    shine[..., :3] = (0.80, 0.94, 1.0)
    shine[..., 3] = 0.55 * (1 - outside) ** 3
    return over(planet, shine)


def shrink(picture, size):
    """Only by whole steps; alpha weighs the colours."""
    step = picture.shape[0] // size
    solid = np.concatenate([picture[..., :3] * picture[..., 3:], picture[..., 3:]], axis=2)
    small = solid.reshape(size, step, size, step, 4).mean(axis=(1, 3))
    small[..., :3] /= np.maximum(small[..., 3:], 1e-6)
    return small


def plate(picture):
    """The rounded plate that a Mac icon sits on: 824 of 1024 points wide, with a shadow."""
    size = picture.shape[0]
    inner = 824 * size // 1024
    line = (np.arange(inner) + 0.5) / inner * size - 0.5
    low = np.clip(line.astype(int), 0, size - 2)
    part = (line - low)[:, None, None]
    rows = picture[low] * (1 - part) + picture[low + 1] * part
    part = (line - low)[None, :, None]
    small = rows[:, low] * (1 - part) + rows[:, low + 1] * part
    result = np.zeros_like(picture)
    edge = (size - inner) // 2
    result[edge:edge + inner, edge:edge + inner] = small

    def inside(shift, soft):
        right, down, _ = places(size)
        half, bend = inner / size, 0.45 * inner / size
        x = np.maximum(np.abs(right) - (half - bend), 0) / bend
        y = np.maximum(np.abs(down - shift) - (half - bend), 0) / bend
        return np.clip((1 - (x ** 2.5 + y ** 2.5) ** 0.4) * bend / soft + 0.5, 0, 1)

    result[..., 3] = inside(0.0, 2 / size)
    shadow = np.zeros_like(picture)
    shadow[..., 3] = 0.35 * inside(0.02, 0.06) ** 1.5
    return over(result, shadow)
