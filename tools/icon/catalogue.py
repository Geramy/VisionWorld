"""Writes the pictures where Xcode looks for them. Runs inside Blender."""
import json

import pictures

INFO = {"author": "xcode", "version": 1}


def describe(folder, **what):
    folder.mkdir(parents=True, exist_ok=True)
    text = json.dumps({**what, "info": INFO}, indent=2)
    (folder / "Contents.json").write_text(text + "\n")


def write_layers(folder, layers):
    """For visionOS, which moves the layers against each other. The first is the nearest."""
    describe(folder, layers=[{"filename": f"{name}.solidimagestacklayer"} for name, _ in layers])
    for name, picture in layers:
        layer = folder / f"{name}.solidimagestacklayer"
        describe(layer)
        image = layer / "Content.imageset"
        describe(image, images=[{"filename": f"{name}.png", "idiom": "vision", "scale": "2x"}])
        pictures.write(image / f"{name}.png", picture, has_alpha=name != "Back")


def write_flat(folder, flat):
    """One for iPhone and iPad, and all sizes that a Mac asks for."""
    images = [{"filename": "Touch.png", "idiom": "universal", "platform": "ios", "size": "1024x1024"}]
    folder.mkdir(parents=True, exist_ok=True)
    pictures.write(folder / "Touch.png", flat, has_alpha=False)
    plate = pictures.plate(flat)
    for size in (16, 32, 64, 128, 256, 512, 1024):
        pictures.write(folder / f"Mac{size}.png", pictures.shrink(plate, size))
    for size in (16, 32, 128, 256, 512):
        for scale in (1, 2):
            images.append({"filename": f"Mac{size * scale}.png", "idiom": "mac",
                           "scale": f"{scale}x", "size": f"{size}x{size}"})
    describe(folder, images=images)


def write(folder, back, middle, front):
    describe(folder)
    write_layers(folder / "AppIcon.solidimagestack",
                 [("Front", front), ("Middle", middle), ("Back", back)])
    write_flat(folder / "AppIcon.appiconset", pictures.over(front, pictures.over(middle, back)))
