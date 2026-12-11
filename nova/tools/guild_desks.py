"""Carve the four working surfaces in a town's adventurers' hall."""
from asset_paths import runtime_path
from grove_models import Cub

PARCHMENT = (212, 187, 133)
FOLD = (151, 121, 80)
INK = (69, 72, 75)
OAK = (112, 77, 51)
LIGHT_OAK = (154, 106, 65)
BRASS = (183, 145, 81)
IRON = (100, 113, 122)
LEAF = (90, 139, 89)


def ledger(c, x, y):
    c.box(x, y, 2, 8, 5, 1, (125, 67, 54))
    c.box(x, y + 1, 3, 7, 3, 1, PARCHMENT)
    c.box(x + 3, y, 3, 1, 5, 1, FOLD)
    for yp in (y + 1, y + 3):
        c.box(x + 1, yp, 4, 2, 1, 1, INK)


def warden(c):
    ledger(c, 2, 2)
    # A crescent horn beside its leather baldric, mouthpiece towards the ledger.
    c.box(15, 5, 2, 6, 3, 2, (161, 129, 95))
    c.box(19, 3, 3, 4, 4, 3, (199, 172, 130))
    c.box(20, 3, 5, 2, 2, 1, (84, 70, 62))
    c.box(13, 4, 2, 3, 2, 2, BRASS)
    c.box(14, 6, 2, 1, 3, 1, OAK)


def factor(c):
    ledger(c, 2, 1)
    # One small balance suspended from a brass beam between two weighing pans.
    c.box(15, 3, 2, 5, 4, 1, IRON)
    c.box(17, 4, 3, 1, 1, 6, BRASS)
    c.box(13, 4, 8, 9, 1, 1, BRASS)
    for x in (13, 21):
        c.box(x, 4, 5, 1, 1, 3, IRON)
        c.box(x - 1, 3, 4, 3, 3, 1, BRASS)


def herbalist(c):
    c.cross_section(3, 2, 2, 7, 6, 3, IRON)
    c.box(4, 3, 5, 5, 4, 1, (71, 85, 74))
    c.box(6, 4, 5, 2, 2, 3, LIGHT_OAK)
    c.box(7, 4, 7, 2, 2, 2, LIGHT_OAK)
    for x, y, height in ((14, 2, 4), (18, 5, 6), (21, 2, 3)):
        c.box(x, y, 2, 2, 2, 2, (135, 84, 63))
        c.box(x, y, 4, 1, 1, height, LEAF)
        c.box(x - 1, y + 1, 3 + height, 3, 2, 1, (154, 157, 91))


def cartographer(c):
    c.box(2, 1, 2, 16, 7, 1, PARCHMENT)
    for x in (2, 16):
        c.box(x, 1, 3, 2, 7, 1, FOLD)
        c.box(x, 2, 4, 2, 5, 1, PARCHMENT)
    for x, y in ((5, 2), (7, 3), (9, 4), (11, 3), (13, 2)):
        c.box(x, y, 3, 2, 1, 1, (104, 137, 147))
    c.cross_section(18, 3, 2, 5, 5, 2, BRASS)
    c.box(19, 4, 4, 3, 3, 1, (199, 189, 151))
    c.box(20, 4, 5, 1, 2, 1, (118, 66, 54))


def carve(folder):
    for build in (warden, factor, herbalist, cartographer):
        c = Cub(24, 10, 11)
        c.box(0, 0, 0, 24, 10, 1, OAK)
        for y in (0, 3, 6):
            c.box(0, y, 1, 24, 2, 1, LIGHT_OAK)
        c.box(0, 9, 1, 24, 1, 1, OAK)
        build(c)
        c.save(folder, "-guild-" + build.__name__, prefix="z" * 47)


if __name__ == "__main__":
    carve(runtime_path("zz-nova-fieldcraft") / "models")
