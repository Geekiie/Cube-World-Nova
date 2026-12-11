"""Carve the two always-known Nova campfire dishes in Alpha's own food style.

Until 2.2.4 Glowcap Broth drew Alpha's ginseng soup and Savanna Hash drew the
pumpkin muffin, so the two dishes every player sees in the crafting window had
no look of their own. Both are bowl-sized like Alpha's soup (8 to 10 voxels),
in a few flat saturated tones, written by fieldcraft_models.alpha_cub.
"""
from asset_paths import runtime_path
from field_voxels import Carving
from fieldcraft_models import alpha_cub

PREFIX = "zzzz-kitchen-"
BOWL = (135, 86, 57); BOWL_DARK = (98, 60, 38); RIM = (170, 112, 74)


def glowcap_broth():
    # Alpha's soup bowl filled with a pale blue broth; two shimmer caps float
    # in it with a cut of ginseng root, the dish's two ingredients.
    s = Carving((10, 10, 7))
    for z in range(0, 5):
        s.bead((0, 0, z), (2.4 + z * .6, 2.4 + z * .6, .75), BOWL_DARK if z < 2 else BOWL)
    s.ring((0, 0, 4.6), (4.6, 4.6), .7, RIM, True)
    s.bead((0, 0, 4.4), (3.7, 3.7, .7), (120, 214, 236))
    for x, y in ((-1.5, -1), (1.6, 1)):
        s.bead((x, y, 5.2), (1.3, 1.3, .8), (138, 252, 255))
        s.box((round(x), round(y), 6), (round(x), round(y), 6), (205, 255, 255))
    s.box((1, -2, 5), (2, -2, 5), (255, 228, 140))
    return s


def savanna_hash():
    # A shallow iron pan heaped with fried pumpkin and onion, short wooden handle.
    s = Carving((12, 10, 5))
    s.bead((-1, 0, .6), (4.4, 3.8, .7), (96, 96, 100))
    s.ring((-1, 0, 1.3), (4.5, 3.9), .6, (124, 124, 128), True)
    s.line([(3.8, 0, 1.2, .7), (5.6, 0, 2, .7)], (122, 76, 44))
    s.bead((-1, 0, 1.6), (3.6, 3, 1.2), (247, 96, 0))
    for n, (x, y) in enumerate(((-3, -1), (-1, 1), (0, -2), (1, 0), (-2, 2), (-1, -1))):
        s.bead((x, y, 2.6), (1, 1, .9), (255, 130, 20) if n % 2 else (255, 108, 0))
    for x, y in ((-2, 0), (0, 2), (1, -1), (-3, 1)):
        s.box((x, y, 3), (x, y, 3), (240, 201, 186))
    for x, y in ((-1, 0), (0, -1), (-3, -1)):
        s.box((x, y, 4), (x, y, 4), (52, 158, 15))
    return s


MODELS = (("glowcap-broth", glowcap_broth, (10, 10, 7)), ("savanna-hash", savanna_hash, (12, 10, 5)))


def generate(folder):
    folder.mkdir(parents=True, exist_ok=True)
    for name, sculpt, dims in MODELS:
        alpha_cub(PREFIX + name + ".cub", dims, sculpt().paint, folder, tone=False)


if __name__ == "__main__":
    generate(runtime_path("zz-nova-fieldcraft") / "models")
