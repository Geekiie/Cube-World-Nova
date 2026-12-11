"""Build the Cliff hook and the Votive wing in Alpha's packed RGB-cube format."""
import argparse
from pathlib import Path
import struct

from asset_paths import runtime_path
from grove_models import Cub


PREFIX = "zzzzzzzzzzzzzzzzzz-"


def cliff_hook():
    model = Cub(17, 17, 21)
    iron = (78, 92, 102)
    edge = (141, 159, 161)
    leather = (107, 69, 47)
    brass = (186, 143, 73)
    # An open iron eye accepts the rope. The four forged flukes turn back
    # toward the eye, with tips visible from either inventory orientation.
    model.box(6, 7, 14, 2, 3, 6, iron)
    model.box(10, 7, 14, 2, 3, 6, edge)
    model.box(7, 7, 19, 4, 3, 2, edge)
    model.box(7, 7, 13, 4, 3, 2, brass)
    model.box(7, 7, 3, 3, 3, 11, iron)
    for z in (8, 10, 12):
        model.box(6, 6, z, 5, 5, 1, leather if z != 12 else brass)
    for dx, dy in ((1, 0), (-1, 0), (0, 1), (0, -1)):
        for radius, height in ((1, 2), (2, 1), (3, 1), (4, 2), (5, 3), (6, 4), (6, 5), (6, 6), (5, 7)):
            x = 8 + dx * radius
            y = 8 + dy * radius
            model.box(x-1, y-1, height, 3, 3, 2, edge if height >= 5 else iron)
        model.box(8+dx*4, 8+dy*4, 8, 1, 1, 2, (175, 183, 166))
    return model


def votive_wing():
    model = Cub(19, 9, 21)
    bronze = (122, 81, 48)
    gold = (209, 169, 91)
    ivory = (224, 216, 177)
    fjord = (84, 141, 150)
    silver = (158, 191, 181)
    # Carved pinions fold around a turquoise pivot. Gaps between the tips
    # and stepped outer edges keep the votive silhouette legible at bag scale.
    model.box(8, 2, 2, 3, 4, 12, bronze)
    model.box(7, 2, 1, 5, 4, 2, gold)
    model.box(7, 2, 13, 1, 3, 6, gold)
    model.box(11, 2, 13, 1, 3, 6, bronze)
    model.box(8, 2, 18, 3, 3, 2, gold)
    for side in (-1, 1):
        for feather, length in enumerate((5, 7, 8)):
            root = 4 + feather * 3
            for step in range(length):
                x = 9 + side * (1 + step)
                z = root + step // 2
                model.box(x, 2, z, 1, 3, 3 if step < length-1 else 2, fjord if feather == 0 else silver)
                model.box(x, 1, z+1, 1, 1, 1, gold if feather == 0 else ivory)
                if step > 1:
                    model.box(x, 4, z, 1, 1, 1, bronze)
    model.box(7, 0, 7, 5, 2, 5, gold)
    model.box(8, 0, 8, 3, 1, 3, (46, 113, 128))
    model.box(8, 0, 10, 1, 1, 1, (163, 228, 212))
    return model


def generate(directory):
    directory.mkdir(parents=True, exist_ok=True)
    for name, model in (("cliff-hook", cliff_hook()), ("votive-wing", votive_wing())):
        (directory / (PREFIX+name+".cub")).write_bytes(struct.pack("<iii",model.w,model.d,model.h)+model.pixels)


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--out", type=Path, default=runtime_path("zz-nova-fieldcraft") / "models")
    generate(parser.parse_args().out)
