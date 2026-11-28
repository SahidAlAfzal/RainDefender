"""Bake both Rain Defender player sheets. Requires Pillow."""
from pathlib import Path

from PIL import Image

ASSETS = Path(__file__).resolve().parents[1] / "assets"
PACK = ASSETS / "GandalfHardcore Character Asset Pack"
SIZE = (800, 448)


def bake(player, shirt, pants):
    layers = [
        PACK / "Character skin colors" / f"Male Skin{player}.png",
        PACK / "Male Clothing" / shirt,
        PACK / "Male Clothing" / pants,
        PACK / "Male Clothing" / "Boots.png",
        PACK / "Male Hair" / f"Male Hair{player}.png",
    ]
    sheet = Image.new("RGBA", SIZE)
    for path in layers:
        with Image.open(path) as layer:
            if layer.size != SIZE:
                raise ValueError(f"{path}: expected {SIZE}, got {layer.size}")
            sheet.alpha_composite(layer.convert("RGBA"))
    destination = ASSETS / "baked" / f"p{player}_sheet.png"
    destination.parent.mkdir(exist_ok=True)
    sheet.save(destination)
    with Image.open(destination) as saved:
        if (saved.mode != "RGBA" or saved.getchannel("A").getextrema() != (0, 255)
                or saved.tobytes() != sheet.tobytes()):
            raise ValueError(f"PNG round-trip verification failed for {destination}")
    print(destination)


if __name__ == "__main__":
    bake(1, "Blue Shirt v2.png", "Blue Pants.png")
    bake(2, "orange Shirt v2.png", "Purple Pants.png")
