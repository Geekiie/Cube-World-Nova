"""Build the ground blankets, laced wool and provision bundles carried on the camp roll."""
from asset_paths import runtime_path
from grove_models import Cub

OCHRE = (155, 110, 62)
MOSS = (97, 117, 84)
MOSS_LIGHT = (128, 142, 104)
LINEN = (196, 185, 143)
LINEN_LIGHT = (218, 207, 165)
HEM = (79, 78, 61)
LEATHER = (114, 80, 51)
WOOD = (140, 100, 66)
GRAIN = (163, 124, 82)
DARK = (81, 65, 52)
CORD = (187, 161, 110)


def bedding(guest):
    mat = Cub(20, 20, 4)
    main, light = ((MOSS, MOSS_LIGHT) if not guest else (OCHRE, (178, 137, 85)))
    mat.cross_section(2, 0, 0, 16, 20, 1, HEM)
    mat.cross_section(3, 1, 1, 14, 18, 1, main)
    # Rolled spare wool at the foot, folded linen at the head; leave the middle low.
    mat.box(3, 1, 1, 14, 3, 2, main)
    mat.box(4, 2, 3, 12, 1, 1, light)
    for x in (5, 14):
        mat.box(x, 1, 2, 1, 3, 1, LEATHER)
        mat.box(x, 2, 3, 1, 1, 1, CORD)
    mat.cross_section(4, 15, 2, 12, 4, 1, LINEN)
    mat.box(5, 16, 3, 10, 1, 1, LINEN_LIGHT)
    for x in range(5, 16, 4):
        mat.box(x, 5, 2, 2, 1, 1, light)
        mat.box(x + 1, 6, 2, 1, 1, 1, light)
    if guest:
        # The second roll has a darned, offset corner and an older diagonal weave.
        for y in range(7, 12):
            x = 6 + (y - 7)
            mat.box(x, y, 2, 2, 1, 1, (137, 88, 61))
            mat.box(x + 3, y, 2, 1, 1, 1, light)
        mat.box(12, 12, 2, 4, 3, 1, MOSS)
        mat.box(13, 13, 3, 2, 1, 1, MOSS_LIGHT)
        mat.box(2, 8, 1, 1, 5, 1, OCHRE)
    else:
        for y in (7, 12):
            mat.box(4, y, 2, 12, 1, 1, (109, 126, 91))
        mat.box(7, 7, 2, 1, 6, 1, (112, 129, 95))
        mat.box(6, 16, 3, 2, 1, 1, LINEN)
    mat.box(3, 11, 2, 1, 4, 1, light)
    mat.box(15, 7, 2, 1, 3, 1, light)
    return mat


def hamper(count):
    crate = Cub(20, 18, 15)
    crate.box(1, 1, 1, 18, 16, 2, DARK)
    for x in (3, 6, 9, 12, 15):
        crate.box(x, 2, 3, 2, 14, 1, WOOD if x % 2 else GRAIN)
    for y in (0, 16):
        for z, shade in ((2, WOOD), (5, GRAIN), (8, WOOD)):
            crate.box(0, y, z, 20, 2, 2, shade)
    for x in (0, 18):
        for z in (2, 5, 8):
            crate.box(x, 1, z, 2, 16, 2, WOOD)
        for y in (0, 15):
            crate.box(x, y, 0, 2, 3, 11, GRAIN)
            crate.box(x, y + 1, 7, 2, 1, 1, DARK)
    parcels = ((2, 3, 3, 8, 6, 7, MOSS), (10, 6, 3, 7, 8, 9, LINEN),
               (3, 9, 3, 7, 6, 11, (143, 86, 73)))
    for x, y, z, width, depth, height, color in parcels[:count]:
        crate.cross_section(x, y, z, width, depth, height - 1, color)
        crate.cross_section(x + 1, y, z + height - 1, width - 2, depth, 1, color)
        mid = x + width // 2
        crate.box(mid, y, z + 1, 1, 1, height - 1, CORD)
        crate.box(mid, y, z + height - 1, 1, depth, 1, CORD)
        crate.box(mid - 1, y + depth // 2, z + height, 2, 1, 1, LEATHER)
    if count==3:
        # The tall madder sack has a folded lip above the front boards. A
        # bleached tape around its neck reads against the dark dyed canvas.
        crate.box(4, 10, 12, 5, 4, 1, LINEN)
        crate.box(5, 11, 13, 3, 2, 1, (166, 110, 88))
        crate.box(7, 13, 12, 2, 2, 1, CORD)
        crate.box(8, 13, 10, 1, 1, 2, CORD)
    return crate


def main():
    dest = runtime_path("zz-nova-fieldcraft") / "models"
    dest.mkdir(exist_ok=True, parents=True)
    prefix = "z" * 103 + "-trail-"
    bedding(False).save(dest, "ground-wool", prefix)
    bedding(True).save(dest, "guest-wool", prefix)
    for count in range(4):
        hamper(count).save(dest, "hamper-" + str(count), prefix)


if __name__ == "__main__":
    main()
