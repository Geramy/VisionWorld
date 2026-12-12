"""Writes a stack of square pictures as one compressed KTX texture with mip levels."""
import struct
import subprocess
import tempfile
from concurrent.futures import ThreadPoolExecutor
from pathlib import Path

import numpy as np
from PIL import Image

BLOCK = 8
# GL_COMPRESSED_RGBA_ASTC_8x8_KHR and its sRGB twin.
PLAIN_FORMAT, SRGB_FORMAT = 0x93B7, 0x93D7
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
    # The compressor keeps two separate values best as three equal ones and alpha.
    x, y = ((pixels * 0.5 + 0.5).clip(0, 1) * 255 + 0.5).astype(np.uint8).transpose(2, 0, 1)
    return Image.fromarray(np.stack([x, x, x, y], axis=2), "RGBA")


def _compress(picture, folder, name, use):
    source, target = folder / f"{name}.png", folder / f"{name}.ktx"
    picture.save(source)
    command = ["xcrun", "TextureConverter", f"--compression_format=ASTC{BLOCK}x{BLOCK}", "--compressor=ARM",
               "--compression_quality=Highest", "--channel_weighting=Linear", "--max_mipmaps=1", "--alpha_mode=Preserve",
               "--disable_annotation", "--file_format=KTX", f"--output={target}", str(source)]
    if use == "color":
        command.insert(2, "--srgb_format")
    subprocess.run(command, check=True, capture_output=True)
    data = target.read_bytes()
    header = KTX_HEADER.unpack_from(data)
    start = KTX_HEADER.size + header[13]
    size = struct.unpack_from("<I", data, start)[0]
    blocks = -(-picture.width // BLOCK)
    if size != blocks * blocks * 16:
        raise ValueError(f"{name}: {size} bytes is not ASTC {BLOCK}x{BLOCK}")
    return data[start + 4 : start + 4 + size]


def write_texture(path, layers, use, pictures=None):
    """`use` is "color" for linear colours with or without alpha, or "slope" for two values from -1 to 1."""
    side = layers[0].shape[0]
    levels = side.bit_length()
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
    internal = SRGB_FORMAT if use == "color" else PLAIN_FORMAT
    header = KTX_HEADER.pack(KTX_MARK, 0x04030201, 0, 1, 0, internal, RGBA, side, side, 0, len(layers), 1, levels, 0)
    path.write_bytes(header + b"".join(struct.pack("<I", len(part)) + part for part in parts))
    print(f"{path.name}: {path.stat().st_size} bytes")
