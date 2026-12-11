"""Carve the cooking pot's own dishes and raw game in Alpha's food style (2.2.223).

The pot reuses Alpha's and Nova's food models wherever one fits (soup bowl, mushroom
skewer, berry mash, muffin, cookie, potions, the fish dishes, the kitchen hash and
broth, the camp teas). These are the kinds that had no model: dubious food, rock-hard
food, a meat skewer, a roast, a meat stew, a curry, a salad, a pie, a flatbread and a
feast, and the three cuts of raw game a hunt leaves (meat, bird, crab). Bowl-sized like
Alpha's soup (8 to 12 voxels), a few flat saturated tones, written by alpha_cub.
Rows are appended to model-slots.tsv after its last row (append-only; see add_slots).
"""
from asset_paths import runtime_path
from field_voxels import Carving
from fieldcraft_models import alpha_cub

BOWL = (135, 86, 57); BOWL_DARK = (98, 60, 38); RIM = (170, 112, 74)
STICK = (176, 128, 74); MEAT = (170, 62, 44); MEAT_DARK = (128, 44, 30); FAT = (240, 214, 196)
SEARED = (118, 58, 28); BONE = (238, 232, 214); PLATE = (214, 214, 220); PLATE_RIM = (178, 178, 188)
CRUST = (214, 150, 66); CRUST_DARK = (176, 112, 44); LEAF = (82, 176, 40); LEAF_DARK = (52, 132, 26)


def bowl(s, fill, depth=5, radius=2.4):
    for z in range(0, depth):
        s.bead((0, 0, z), (radius + z * .6, radius + z * .6, .75), BOWL_DARK if z < 2 else BOWL)
    top = depth - .4
    s.ring((0, 0, top), (radius + depth * .6 - .2, radius + depth * .6 - .2), .7, RIM, True)
    s.bead((0, 0, top - .2), (radius + depth * .6 - 1.1, radius + depth * .6 - 1.1, .7), fill)
    return top


def dubious():
    # A bowl of grey-violet mush with a few bubbles and something sticking out.
    s = Carving((10, 10, 8))
    top = bowl(s, (124, 112, 132))
    for x, y in ((-1, -1), (1, 1), (2, -1)):
        s.bead((x, y, top + .6), (1, 1, .8), (148, 134, 156))
    for x, y in ((-2, 1), (1, -2)):
        s.box((x, y, round(top) + 1), (x, y, round(top) + 1), (196, 186, 204))
    s.line([(0, 1, top, .5), (-1, 2, top + 2.5, .5)], (92, 80, 70))
    return s


def rock_hard():
    # A lumpy grey cake, hard as a stone.
    s = Carving((9, 9, 6))
    s.bead((0, 0, 1.6), (3.6, 3.2, 1.8), (120, 118, 112))
    s.bead((-1, 1, 2.8), (2.2, 1.8, 1.3), (138, 136, 128))
    s.bead((1.5, -1, 2.6), (1.6, 1.6, 1.1), (104, 102, 98))
    for x, y in ((-2, -1), (1, 1), (0, -2)):
        s.box((x, y, 4), (x, y, 4), (160, 156, 148))
    return s


def meat_skewer():
    # Three seared chunks on a stick, a cut of fat between.
    s = Carving((15, 6, 6))
    s.line([(-7, 0, 2, .6), (7, 0, 2, .6)], STICK)
    for n, x in enumerate((-3.6, 0, 3.6)):
        s.bead((x, 0, 2.4), (1.5, 1.6, 1.6), MEAT if n % 2 == 0 else SEARED)
        s.box((round(x), 0, 4), (round(x), 0, 4), MEAT_DARK)
    for x in (-1.8, 1.8):
        s.bead((x, 0, 2.2), (.6, 1.1, 1.1), FAT)
    return s


def roast():
    # A drumstick roast on a plate.
    s = Carving((12, 10, 7))
    s.bead((0, 0, .5), (5, 4.2, .6), PLATE)
    s.ring((0, 0, .9), (5, 4.2), .5, PLATE_RIM, True)
    s.bead((-1, 0, 2.6), (3, 2.4, 1.9), SEARED)
    s.bead((-1.4, -.3, 3.4), (2, 1.6, 1), MEAT)
    s.line([(1.4, 0, 2.6, .8), (4, 0, 3.4, .6)], BONE)
    s.bead((4.2, 0, 3.6), (.9, .9, .9), BONE)
    return s


def stew():
    # Alpha's soup bowl with brown stew, chunks of meat and carrot.
    s = Carving((10, 10, 7))
    top = bowl(s, (146, 84, 40))
    for x, y in ((-1.5, -1), (1.4, 1.1)):
        s.bead((x, y, top + .7), (1.1, 1.1, .8), MEAT)
    for x, y in ((1, -1.6), (-1.6, 1.4)):
        s.box((round(x), round(y), round(top) + 1), (round(x), round(y), round(top) + 1), (255, 132, 20))
    s.box((0, 0, round(top) + 1), (0, 0, round(top) + 1), LEAF)
    return s


def curry():
    # A wide bowl of orange curry with a mound of pale grains at one side.
    s = Carving((11, 11, 6))
    top = bowl(s, (236, 132, 24), depth=4, radius=3)
    s.bead((1.4, 1.2, top + .6), (1.8, 1.6, .9), (246, 238, 212))
    for x, y in ((-1.6, -1), (-0.4, -2)):
        s.box((round(x), round(y), round(top) + 1), (round(x), round(y), round(top) + 1), (200, 70, 30))
    s.box((-2, 1, round(top) + 1), (-2, 1, round(top) + 1), LEAF)
    return s


def salad():
    # A bowl heaped with green leaves, red and orange bits.
    s = Carving((10, 10, 8))
    top = bowl(s, LEAF_DARK)
    for x, y, c in ((-1, -1, LEAF), (1, 1, LEAF), (1.5, -1.5, LEAF_DARK), (-1.5, 1.4, LEAF)):
        s.bead((x, y, top + .9), (1.3, 1.3, 1), c)
    for x, y, c in ((0, 0, (226, 44, 44)), (2, 0, (255, 140, 20)), (-2, -1, (226, 44, 44))):
        s.box((x, y, round(top) + 2), (x, y, round(top) + 2), c)
    return s


def pie():
    # A round golden pie with a lattice top, a slice of berry filling showing.
    s = Carving((11, 11, 5))
    s.bead((0, 0, 1), (4.6, 4.6, 1.2), CRUST_DARK)
    s.bead((0, 0, 2), (4.2, 4.2, 1), (160, 40, 70))
    for i in (-2, 0, 2):
        s.line([(i, -4, 2.8, .5), (i, 4, 2.8, .5)], CRUST)
        s.line([(-4, i, 2.9, .5), (4, i, 2.9, .5)], CRUST)
    s.ring((0, 0, 2.6), (4.3, 4.3), .7, CRUST, True)
    return s


def flatbread():
    # A round flatbread with toasted spots, folded a little at one edge.
    s = Carving((11, 10, 4))
    s.bead((0, 0, 1), (4.6, 3.8, .8), (232, 190, 110))
    s.bead((2.6, 0, 1.8), (1.6, 3, .7), (222, 176, 96))
    for x, y in ((-2, -1), (0, 1), (-1, 2), (1, -2)):
        s.box((x, y, 2), (x, y, 2), (160, 104, 44))
    s.box((-3, 0, 2), (-3, 0, 2), LEAF)
    return s


def feast():
    # A wide plate: a drumstick, a fish, greens and a slice of bread.
    s = Carving((14, 12, 7))
    s.bead((0, 0, .5), (6.2, 5.2, .6), PLATE)
    s.ring((0, 0, .9), (6.2, 5.2), .5, PLATE_RIM, True)
    s.bead((-2, -1.2, 2.2), (2, 1.6, 1.4), SEARED)
    s.line([(-.4, -1.2, 2.2, .6), (1.4, -2, 2.8, .5)], BONE)
    s.bead((1.8, 1.6, 1.8), (2.4, 1, .9), (120, 150, 190))
    s.box((4, 1, 2), (4, 2, 2), (90, 116, 150))
    s.bead((-2.4, 2.2, 1.9), (1.4, 1.2, 1), LEAF)
    s.bead((2.6, -1.8, 1.8), (1.2, 1.2, .9), (232, 190, 110))
    s.box((0, 0, 2), (0, 0, 2), (255, 140, 20))
    return s


def raw_meat():
    # A red cut with a white band of fat, the shape of Alpha's chunky goods.
    s = Carving((9, 7, 5))
    s.bead((0, 0, 1.6), (3.6, 2.6, 1.6), MEAT)
    s.bead((.5, .2, 2.4), (2.4, 1.8, 1), (196, 78, 60))
    s.line([(-3, -1.6, 1.8, .6), (3, -1.8, 1.8, .6)], FAT)
    s.box((-1, 1, 3), (0, 1, 3), MEAT_DARK)
    return s


def raw_bird():
    # A pale plucked drumstick.
    s = Carving((10, 6, 6))
    s.bead((-1.5, 0, 2), (2.6, 2, 1.8), (240, 196, 170))
    s.bead((-1.8, 0, 2.8), (1.6, 1.4, 1), (250, 214, 190))
    s.line([(1, 0, 2, .7), (3.6, 0, 2.6, .5)], BONE)
    s.bead((3.9, 0, 2.7), (.8, .8, .8), BONE)
    return s


def crab_meat():
    # A red crab claw, cracked to show the white meat.
    s = Carving((10, 7, 5))
    s.bead((-1, 0, 1.8), (3, 2, 1.6), (220, 70, 40))
    s.bead((2.4, -1, 1.8), (1.6, .9, 1), (220, 70, 40))
    s.bead((2.4, 1, 1.8), (1.6, .8, .9), (196, 56, 30))
    s.bead((-1.6, .2, 2.8), (1.6, 1.2, .8), (246, 238, 228))
    return s


MODELS = (
    ("cook-dubious", dubious, (10, 10, 8)), ("cook-rock-hard", rock_hard, (9, 9, 6)),
    ("cook-meat-skewer", meat_skewer, (15, 6, 6)), ("cook-roast", roast, (12, 10, 7)),
    ("cook-stew", stew, (10, 10, 7)), ("cook-curry", curry, (11, 11, 6)), ("cook-salad", salad, (10, 10, 8)),
    ("cook-pie", pie, (11, 11, 5)), ("cook-flatbread", flatbread, (11, 10, 4)), ("cook-feast", feast, (14, 12, 7)),
    ("cook-raw-meat", raw_meat, (9, 7, 5)), ("cook-raw-bird", raw_bird, (10, 6, 6)), ("cook-crab-meat", crab_meat, (10, 7, 5)),
)


def generate(folder):
    folder.mkdir(parents=True, exist_ok=True)
    for name, sculpt, dims in MODELS:
        alpha_cub(name + ".cub", dims, sculpt().paint, folder, tone=False)


def add_slots(owner_folder):
    """Append one row per new model after the register's last row (rows are never renumbered)."""
    register = owner_folder / "model-slots.tsv"
    raw = register.read_bytes()
    newline = b"\r\n" if b"\r\n" in raw else b"\n"
    text = raw.decode("utf-8")
    known = {line.split("\t", 1)[1].strip() for line in text.splitlines() if "\t" in line and not line.startswith("#")}
    last = max(int(line.split("\t", 1)[0]) for line in text.splitlines() if "\t" in line and not line.startswith("#"))
    rows = []
    for name, _, _ in MODELS:
        entry = "zz-nova-fieldcraft/" + name + ".cub"
        if entry in known: continue
        last += 1
        rows.append(f"{last}\t{entry}".encode("utf-8"))
    if rows:
        if not raw.endswith(newline): raw += newline
        register.write_bytes(raw + newline.join(rows) + newline)
    return rows


if __name__ == "__main__":
    owner = runtime_path("zz-nova-fieldcraft")
    generate(owner / "models")
    for row in add_slots(owner):
        print(row.decode())
