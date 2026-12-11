"""Carve the watchman's shield horse and the scout's fletching bench."""
from asset_paths import runtime_path
from grove_models import Cub

OAK = (105, 76, 52)
GRAIN = (142, 105, 70)
RAW = (174, 136, 90)
STRAP = (78, 61, 47)
IRON = (85, 91, 92)
EDGE = (158, 163, 152)
BRASS = (186, 151, 81)


def shield_horse(folder):
    model = Cub(38, 16, 31)
    for x in (3, 31):
        model.box(x - 2, 1, 0, 7, 14, 2, OAK)
        model.box(x, 8, 2, 3, 4, 24, GRAIN)
        model.box(x, 7, 25, 3, 5, 2, RAW)
    model.box(2, 9, 7, 34, 3, 3, OAK)
    model.box(1, 8, 21, 36, 3, 3, GRAIN)
    for center, z, face in ((11, 6, (102, 126, 123)), (26, 8, (145, 87, 71))):
        # Narrow point, rounded shoulder and an iron-bound projecting boss.
        widths = (1, 2, 3, 4, 5, 5, 6, 6, 6, 6, 6, 6, 6, 6, 6, 5, 5, 4)
        for row, wide in enumerate(widths):
            y = 4 + row // 6
            model.box(center - wide, y, z + row, 2 * wide + 1, 2, 1, IRON)
            if row not in (0, len(widths) - 1):
                model.box(center - wide + 1, y - 1, z + row, 2 * wide - 1, 1, 1, face)
                model.box(center, y - 1, z + row, 1, 1, 1, RAW)
        model.box(center-2, 3, z+8, 5, 2, 5, IRON)
        model.box(center-1, 2, z+9, 3, 2, 3, EDGE)
        model.box(center, 1, z+10, 1, 2, 1, BRASS)
    model.save(folder, "44-guild-shield-horse", prefix="")


def fletchers_bench(folder):
    model = Cub(38, 18, 27)
    for x in (3, 30):
        for y in (3, 11):
            model.box(x, y, 0, 4, 4, 10, OAK)
    model.box(4, 10, 5, 30, 3, 2, GRAIN)
    for y in (1, 5, 9, 13):
        model.box(1, y, 10, 35, 4, 2, GRAIN if y == 9 else RAW)
    # A waxed bow on the near edge has a bent stave and its own string.
    for x in range(23):
        bend = 5 - abs(x - 11) // 2
        model.box(2 + x, 3 + bend, 12, 1, 2, 2, STRAP if 9 <= x <= 13 else OAK)
        model.box(2 + x, 3, 12, 1, 1, 1, (207, 194, 158))
    model.cross_section(26, 8, 12, 9, 8, 9, (140, 89, 57))
    model.cross_section(26, 8, 18, 9, 8, 2, STRAP)
    for x, y, h, f in ((28, 11, 5, (220, 209, 176)), (32, 13, 6, (166, 102, 82)), (30, 9, 4, (191, 195, 162))):
        model.box(x, y, 19, 1, 1, h, GRAIN)
        model.box(x-1, y, 17+h, 3, 1, 2, f)
        model.box(x, y, 19+h, 1, 1, 1, f)
    model.box(8, 11, 12, 9, 3, 1, (187, 178, 146))
    model.box(10, 12, 13, 5, 1, 1, IRON)
    model.save(folder, "45-guild-fletchers-bench", prefix="")


if __name__ == "__main__":
    models = runtime_path("zzz-nova-motion") / "models"
    shield_horse(models)
    fletchers_bench(models)
