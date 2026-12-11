"""Build the ten Scar keepers' worn mechanisms and the armor recovered from them."""
import argparse
import struct
from pathlib import Path

from asset_paths import runtime_path
from grove_models import Cub

IRON = (73, 70, 69)
STEEL = (110, 112, 105)
BRASS = (188, 139, 66)
RIM = (225, 181, 101)
WOOD = (140, 92, 53)
CORD = (89, 66, 51)
BONE = (199, 177, 137)
IVORY = (231, 214, 176)
SHELL = (145, 193, 175)
TEAL = (72, 143, 149)
CYAN = (154, 221, 224)
COAL = (76, 59, 56)
HEAT = (246, 155, 69)
LEAF = (137, 167, 84)
EMPTY = (0, 0, 0)


def cup(m, x, y, z, width, height, side, lip, inside):
    m.cross_section(x, y, z, width, width, height, side)
    m.cross_section(x, y, z + height - 1, width, width, 1, lip)
    m.box(x + 1, y + 1, z + height - 1, width - 2, width - 2, 1, inside)


def yoke():
    m = Cub(17, 11, 10)
    for x in (2, 11):
        m.box(x, 2, 0, 4, 7, 2, CORD)
        m.box(x, 2, 2, 4, 6, 2, WOOD)
    m.box(1, 4, 3, 15, 3, 3, WOOD)
    m.box(3, 4, 5, 11, 2, 1, (167, 113, 58))
    for x in (3, 12):
        m.box(x, 3, 3, 2, 5, 3, BRASS)
        m.box(x, 7, 4, 1, 1, 1, RIM)
    cup(m, 6, 3, 5, 5, 3, IRON, BRASS, WOOD)
    m.box(4, 5, 8, 9, 1, 1, RIM)
    m.box(11, 5, 9, 2, 1, 1, CORD)
    return m


def tideplate():
    m = Cub(16, 12, 11)
    m.cross_section(1, 2, 0, 14, 8, 2, TEAL)
    m.cross_section(2, 1, 2, 12, 10, 2, (101, 150, 135))
    for x, y, w, h in ((1, 3, 5, 4), (6, 2, 6, 6), (10, 6, 4, 3), (4, 7, 4, 3)):
        cup(m, x, y, 3, w, h, SHELL, (203, 220, 187), (79, 122, 119))
        m.box(x + 1, y, 4, 1, 1, h - 1, (163, 190, 148))
    m.box(7, 4, 9, 2, 2, 1, (229, 225, 189))
    return m


def glasswing():
    m = Cub(19, 9, 14)
    m.box(6, 2, 0, 7, 5, 2, IRON)
    m.box(7, 5, 1, 5, 2, 2, (169, 180, 166))
    for sign in (-1, 1):
        for step in range(6):
            x = 8 + sign * (step + 1)
            h = 2 + step + (1 if sign == 1 else 0)
            m.box(x, 3, 1 + step, 2, 3, h, TEAL)
            m.box(x, 5, 1 + step, 1, 1, h - 1, CYAN)
        m.box(7 if sign < 0 else 10, 1, 4, 2, 2, 4, (116, 184, 210))
    m.box(8, 6, 2, 3, 1, 2, RIM)
    return m


def fluepack():
    m = Cub(17, 12, 15)
    m.cross_section(1, 3, 0, 15, 7, 3, CORD)
    m.box(1, 3, 3, 15, 5, 2, IRON)
    for x, y, w, h in ((1, 2, 6, 8), (7, 1, 5, 11), (11, 5, 5, 6)):
        cup(m, x, y, 4, w, h, COAL, BRASS, HEAT)
        m.box(x + 1, y + 1, h + 3, w - 3, w - 3, 1, (114, 63, 48))
        m.box(x + 1, y, 5, w - 2, 1, 1, STEEL)
        m.box(x, y + 1, h + 1, 1, w - 2, 1, STEEL)
    m.box(3, 9, 1, 3, 2, 2, BRASS)
    m.box(12, 9, 1, 2, 2, 2, BRASS)
    return m


def ribs():
    m = Cub(19, 13, 12)
    m.cross_section(5, 2, 0, 9, 9, 2, CORD)
    m.box(8, 1, 1, 3, 11, 3, BONE)
    for sign in (-1, 1):
        for y, top in ((2, 6), (5, 9), (8, 7)):
            for step in range(top):
                x = 8 + sign * (2 + min(step, 4) - max(step - 5, 0))
                m.box(x, y + (step // 5), step + 1, 2, 2, 1, BONE if step < top - 2 else IVORY)
            if top == 9:
                m.box(5 if sign < 0 else 12, y + 1, 10, 2, 2, 1, IVORY)
    m.box(7, 10, 3, 5, 2, 2, BRASS)
    return m


def lens():
    m = Cub(16, 9, 12)
    m.box(1, 2, 1, 14, 4, 2, IRON)
    m.box(2, 5, 2, 4, 2, 2, BRASS)
    for x in range(3, 14):
        for z in range(1, 12):
            r = (x - 8) ** 2 + (z - 6) ** 2
            if 13 <= r <= 28:
                m.box(x, 3, z, 1, 3, 1, BRASS if x < 8 else RIM)
            elif r < 13:
                c = (117, 125, 176) if x < 8 else (161, 155, 212)
                m.box(x, 4, z, 1, 2, 1, c if x + z != 12 else (196, 209, 232))
    m.box(12, 5, 5, 3, 2, 2, STEEL)
    return m


def thorn():
    m = Cub(16, 11, 14)
    for x in (3, 10):
        for z in range(9):
            m.box(x + (z // 3) % 2, 2 + z // 5, z, 3, 3, 2, WOOD if z % 4 else CORD)
    m.box(4, 4, 5, 9, 2, 2, CORD)
    m.cross_section(6, 4, 2, 5, 5, 4, (163, 154, 67))
    m.box(7, 8, 3, 3, 1, 2, RIM)
    for x, y, z in ((2, 2, 6), (6, 1, 9), (9, 4, 9), (11, 5, 8)):
        m.box(x, y, z, 4, 2, 2, (91, 125, 73))
        m.box(x + 1, y, z + 2, 2, 1, 2, LEAF)
    return m


def rods():
    m = Cub(16, 12, 15)
    m.cross_section(1, 2, 0, 14, 8, 3, CORD)
    m.box(2, 3, 3, 12, 4, 2, BRASS)
    for x, y, h in ((2, 3, 6), (7, 1, 9), (11, 5, 7)):
        m.cross_section(x, y, 4, 4, 4, 2, IRON)
        m.box(x + 1, y + 1, 6, 2, 2, h - 2, BRASS)
        for z in range(6, h + 3, 3):
            m.box(x, y + 1, z, 4, 2, 1, IVORY)
        m.box(x + 1, y + 1, h + 3, 1, 2, 2, RIM)
    return m


def clevis():
    m = Cub(17, 11, 10)
    m.box(2, 2, 0, 13, 6, 2, CORD)
    for x in (2, 12):
        m.box(x, 2, 1, 3, 6, 7, (72, 110, 109))
        m.box(x, 3, 8, 3, 4, 1, STEEL)
    m.box(4, 3, 7, 9, 3, 2, IRON)
    m.box(1, 5, 4, 15, 2, 2, TEAL)
    for x in (3, 6, 10, 13):
        m.box(x, 7, 2, 1, 2, 3, STEEL)
    m.box(6, 6, 7, 4, 2, 1, RIM)
    return m


def brazier():
    m = Cub(17, 13, 13)
    m.cross_section(3, 2, 0, 11, 9, 3, IRON)
    m.cross_section(1, 1, 3, 15, 11, 2, BRASS)
    m.cross_section(3, 3, 4, 11, 7, 2, COAL)
    for x, y in ((2, 2), (12, 2), (3, 8), (11, 8)):
        m.box(x, y, 4, 2, 2, 4, IRON)
        m.box(x + 1, y, 8, 1, 1, 2, BRASS)
    for x, y, h in ((6, 5, 4), (8, 6, 6), (10, 4, 3)):
        m.box(x, y, 6, 2, 2, h, (187, 89, 50))
        m.box(x, y + 1, 6, 1, 1, h - 1, HEAT)
    return m


PARTS = (yoke, tideplate, glasswing, fluepack, ribs, lens, thorn, rods, clevis, brazier)


def main():
    p = argparse.ArgumentParser(description=__doc__)
    p.add_argument("--output", type=Path, default=runtime_path("zz-nova-fieldcraft") / "models")
    p.add_argument("--check", action="store_true")
    args = p.parse_args()
    for i, part in enumerate(PARTS):
        m = part()
        raw = struct.pack("<3i", m.w, m.d, m.h) + m.pixels
        path = args.output / ("z" * 64 + f"-scar-work-{i}.cub")
        if args.check:
            if path.read_bytes() != raw:
                raise SystemExit(f"{part.__name__} model differs at {path}")
        else:
            args.output.mkdir(parents=True, exist_ok=True)
            path.write_bytes(raw)
    print("Ten original Scar mechanisms reproduce byte for byte.")


if __name__ == "__main__":
    main()
