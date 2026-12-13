"""Writes a stack of square pictures as one compressed KTX texture with mip levels."""
import struct
import subprocess
import tempfile
from concurrent.futures import ThreadPoolExecutor
from pathlib import Path

import numpy as np
from PIL import Image

# For each use the side of a block of ASTC, and the number of that format in OpenGL. Four
# values that have nothing to do with each other need smaller blocks.
FORMATS = {"slope": (8, 0x93B7), "color": (8, 0x93D7), "detail": (6, 0x93B4)}
RGBA = 0x1908
KTX_HEADER = struct.Struct("<12s13I")
KTX_MARK = b"\xabKTX 11\xbb\r\n\x1a\n"


def halve(pixels):
    return 0.25 * (pixels[::2, ::2] + pixels[1::2, ::2] + pixels[::2, 1::2] + pixels[1::2, 1::2])


def _to_srgb(linear):
    return np.where(linear <= 0.0031308, linear * 12.92, 1.055 * np.maximum(linear, 1e-9) ** (1 / 2.4) - 0.055)


def _picture(pixels, use):
    if use == "color":
        shown = (_to_srgb(pixels[..., :3]) * 255 + 0.5).astype(np.uint8)
        if pixels.shape[2] == 4:
            return Image.fromarray(np.dstack([shown, (pixels[..., 3] * 255 + 0.5).astype(np.uint8)]), "RGBA")
        return Image.fromarray(shown, "RGB")
    if use == "detail":
        x, brightness, hue, y = pixels.transpose(2, 0, 1)
        stored = np.stack([x * 127 + 128, brightness * 255, hue * 255 + 128, y * 127 + 128], axis=2)
        return Image.fromarray((stored + 0.5).clip(0, 255).astype(np.uint8), "RGBA")
    # The compressor keeps two separate values best as three equal ones and alpha.
    x, y = ((pixels * 0.5 + 0.5).clip(0, 1) * 255 + 0.5).astype(np.uint8).transpose(2, 0, 1)
    return Image.fromarray(np.stack([x, x, x, y], axis=2), "RGBA")


def _compress(picture, folder, name, use):
    side = FORMATS[use][0]
    source, target = folder / f"{name}.png", folder / f"{name}.ktx"
    picture.save(source)
    command = ["xcrun", "TextureConverter", f"--compression_format=ASTC{side}x{side}", "--compressor=ARM",
               "--compression_quality=Highest", "--channel_weighting=Linear", "--max_mipmaps=1", "--alpha_mode=Preserve",
               "--disable_annotation", "--file_format=KTX", f"--output={target}", str(source)]
    if use == "color":
        command.insert(2, "--srgb_format")
    subprocess.run(command, check=True, capture_output=True)
    data = target.read_bytes()
    header = KTX_HEADER.unpack_from(data)
    start = KTX_HEADER.size + header[13]
    size = struct.unpack_from("<I", data, start)[0]
    blocks = -(-picture.width // side)
    if size != blocks * blocks * 16:
        raise ValueError(f"{name}: {size} bytes is not ASTC {side}x{side}")
    return data[start + 4 : start + 4 + size]


def write_texture(path, layers, use, pictures=None, only_largest=False):
    """`use` is "color" for linear colours with or without alpha, "slope" for two values from -1 to 1,
    or "detail" for a slope, a brightness and a hue, in the order of ground_detail() in GroundTexture.h."""
    side = layers[0].shape[0]
    levels = 1 if only_largest else side.bit_length()
    with tempfile.TemporaryDirectory() as temporary, ThreadPoolExecutor() as pool:
        folder = Path(temporary)
        jobs = []
        for level in range(levels):
            jobs.append([pool.submit(_compress, _picture(layer, use), folder, f"{level}-{i}", use)
                         for i, layer in enumerate(layers)])
            if level == 0 and pictures:
                pictures.mkdir(parents=True, exist_ok=True)
                for i, layer in enumerate(layers):
                    _picture(layer, use).convert("RGB").save(pictures / f"{use}-{i}.png")
            if level + 1 < levels:
                layers = [halve(layer) for layer in layers]
        parts = [b"".join(job.result() for job in level) for level in jobs]
    internal = FORMATS[use][1]
    header = KTX_HEADER.pack(KTX_MARK, 0x04030201, 0, 1, 0, internal, RGBA, side, side, 0, len(layers), 1, levels, 0)
    path.write_bytes(header + b"".join(struct.pack("<I", len(part)) + part for part in parts))
    print(f"{path.name}: {path.stat().st_size} bytes")
