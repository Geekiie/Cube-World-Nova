"""Rebuild tackle and cooked fish using the Alpha RGB voxel format."""
from pathlib import Path
from asset_paths import runtime_path
import argparse
import struct

from grove_models import Cub


def cane():
    m = Cub(8, 8, 23)
    for h in range(21):
        y = 2 + max(0, h - 11) // 3
        m.box(3, y, h, 2 if h < 14 else 1, 2, 1,
              (102, 69, 44) if h < 5 else (192, 155, 85) if h % 5 else (112, 112, 72))
    # The native cast supplies the moving line and cork. An extra solid cork
    # permanently tied to the inventory cane would hang from it during play.
    for z,y in ((3,2),(8,2),(13,3),(18,4),(20,5)):
        m.box(3,y,z,1,2,1,(227,197,123))
    m.box(1, 1, 4, 5, 4, 3, (115, 83, 49))
    m.box(0, 1, 4, 1, 4, 3, (172, 133, 70))
    m.box(2, 0, 5, 3, 1, 1, (209, 198, 143))
    m.box(0,2,5,2,1,1,(89,66,49))
    m.box(5,1,6,1,1,2,(185,148,89))
    return m


def bait():
    m = Cub(8, 8, 7)
    m.cross_section(1, 1, 0, 6, 6, 1, (74, 63, 48))
    m.cross_section(0, 0, 1, 8, 8, 2, (130, 106, 74))
    m.cross_section(1, 1, 3, 6, 6, 2, (69, 132, 119))
    for x, y in [(2, 3), (4, 2), (5, 5)]:
        m.box(x, y, 4, 2, 2, 2, (153, 207, 154))
        m.box(x,y,6,1,1,1,(195,221,157))
    return m


def bowl(stock, flesh):
    m = Cub(10, 10, 6)
    m.cross_section(2, 2, 0, 6, 6, 1, (86, 60, 48))
    m.cross_section(1, 1, 1, 8, 8, 2, (135, 82, 54))
    m.cross_section(0, 0, 3, 10, 10, 1, (184, 124, 75))
    m.cross_section(1, 1, 4, 8, 8, 1, stock)
    if stock[0]>205:  # Clear koi broth and a slice of orange skin.
        m.box(2,2,5,2,3,1,flesh)
        m.box(3,3,5,1,2,1,(189,103,59))
        m.box(6,5,5,1,2,1,(122,152,66))
    elif stock[1]>165:  # Thick lake chowder exposes the pale flaked fish.
        for x,y in ((2,2),(4,3),(6,5),(3,6)):
            m.box(x,y,5,2,1,1,flesh)
    else:  # Marine kelp lies in ribbons around a potato.
        for x,y in ((2,2),(3,3),(3,4),(5,5),(6,6)):
            m.box(x,y,5,2,1,1,(86,112,65))
        m.box(5,2,5,2,2,1,flesh)
    return m


def skewer(perch):
    m = Cub(14, 6, 5)
    m.box(0, 2, 2, 14, 1, 1, (153, 109, 69))
    if perch:
        m.box(3, 1, 1, 7, 4, 2, (168, 125, 80))
        m.box(5, 1, 3, 4, 4, 1, (120, 125, 101))
        m.box(4, 0, 2, 2, 2, 1, (153, 95, 64))
        m.box(9, 1, 2, 2, 2, 2, (157, 104, 69))
        m.box(3, 1, 3, 1, 1, 1, (70, 60, 47))
        for x in (4,6,8):m.box(x,2,3,1,2,1,(93,81,63))
    else:
        for x in [2, 6, 10]:
            m.box(x, 1, 1, 3, 3, 3, (191, 137, 83))
            m.box(x, 1, 4, 1, 3, 1, (128, 84, 56))
            m.box(x + 2, 0, 2, 1, 4, 1, (111, 139, 65))
            # The blistered pepper skin curls up over a seared edge, leaving daylight under its tip.
            m.box(x+1,0,3,1,2,1,(172,85,47))
            m.box(x,0,4,2,1,1,(213,128,68))
    return m


def rolls():
    m = Cub(12, 8, 5)
    m.cross_section(0, 0, 0, 12, 8, 1, (91, 122, 67))
    for x in [2, 7]:
        m.cross_section(x, 2, 1, 4, 5, 3, (64, 94, 75))
        m.cross_section(x, 2, 4, 4, 5, 1, (223, 205, 155))
        m.box(x + 1, 3, 4, 2, 2, 1, (190, 142, 97))
        m.box(x+1,3,4,1,1,1,(118,169,146))
    return m


def smoked():
    m = Cub(14, 8, 5)
    m.cross_section(0, 0, 0, 14, 8, 1, (122, 91, 58))
    m.cross_section(1, 1, 1, 12, 6, 2, (101, 91, 73))
    m.cross_section(2, 2, 3, 9, 4, 1, (204, 137, 91))
    for x in [3, 6, 9]:
        m.box(x, 2, 4, 1, 3, 1, (151, 92, 63))
    for x in [1,5,9,12]:m.box(x,0,0,1,8,1,(81,64,48))
    return m


def build(dest):
    dest.mkdir(parents=True, exist_ok=True)
    models = {"rod": cane(), "bait": bait(), "perch": skewer(True), "skewers": skewer(False),
              "broth": bowl((211, 168, 81), (212, 182, 130)),
              "chowder": bowl((201, 188, 142), (157, 162, 138)),
              "stew": bowl((152, 99, 65), (185, 139, 91)), "rolls": rolls(), "char": smoked()}
    for name, model in models.items():
        data = struct.pack("<iii", model.w, model.d, model.h) + model.pixels
        (dest / ("zzzz-fish-" + name + ".cub")).write_bytes(data)


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("output", nargs="?", type=Path,
                        default=runtime_path("zz-nova-fieldcraft") / "models")
    build(parser.parse_args().output)
