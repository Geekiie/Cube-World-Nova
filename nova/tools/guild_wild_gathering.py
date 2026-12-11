"""Carve the twelve town-guild gatherables that still borrowed vanilla sprites.

Until 2.2.3 the six surface herbs and six gallery minerals drew an unrelated
Alpha material (a parrot feather for wind nettle, a fire cube for amber resin,
plant fibre for both larkspur and tomb flax). Each now has its own small
Alpha-scale ground model. 2.2.4: written with fieldcraft_models.alpha_cub
(flat saturated tones stepped per height layer, cropped to the piece) because
the per-voxel grain of 2.2.3 did not match any Alpha item. The six remedy herbs stay in
guild_medicinals.py.
"""
from math import cos, pi, sin
from asset_paths import runtime_path
from field_voxels import Carving
from fieldcraft_models import alpha_cub

PREFIX = "z" * 62 + "-"
STEM = (88, 118, 70); STEM_DARK = (66, 92, 58); LEAF = (104, 146, 78); LEAF_LIGHT = (146, 180, 96)
BARK = (112, 80, 54); BARK_DARK = (78, 56, 42); BIRCH = (222, 218, 200); BIRCH_MARK = (58, 54, 52)
AMBER = (214, 132, 42); AMBER_LIGHT = (246, 190, 86); AMBER_DEEP = (156, 82, 34)


def vervain():
    s = Carving((11, 9, 15))
    s.line([(0, 0, 0, .8), (0, 0, 6, .7), (-1, 0, 9, .6)], STEM)
    for top, lean in ((13, -3), (12, 2), (10, 4)):
        s.line([(0, 0, 5, .6), (lean * .6, 0, top - 4, .6), (lean, 0, top, .55)], STEM)
        for i in range(4):
            s.bead((lean - i * .1, (i % 2) - .5, top - i * 1.2), (.9, .9, .7), (150, 132, 196) if i % 2 else (118, 104, 170))
    for side in (-1, 1):
        s.line([(0, 0, 2, .7), (side * 3, 0, 3, .8), (side * 4, 0, 4, .55)], LEAF)
    return s


def resin():
    s = Carving((13, 11, 9))
    s.bead((0, 0, 2), (5.5, 4, 1.8), BARK)
    for x in (-4, -1, 2, 5):
        s.line([(x, -3, 3, .6), (x - 1, 3, 3, .6)], BARK_DARK)
    for (x, y, z), r in (((-2, -1, 4), 2.1), ((2, 1, 4), 1.7), ((0, -2, 5), 1.3), ((4, -1, 3.5), 1.1)):
        s.bead((x, y, z), (r, r * .9, r), AMBER)
        s.bead((x - .4, y - .4, z + r * .5), (r * .45, r * .45, r * .4), AMBER_LIGHT)
    s.line([(-2, -1, 6, .7), (-2, -1, 7, .5)], AMBER_DEEP)
    return s


def larkspur():
    s = Carving((11, 9, 11))
    s.line([(0, 0, 0, .7), (0, 0, 5, .6)], STEM_DARK)
    for i, (x, y, z) in enumerate(((-2, -1, 6), (2, 1, 7), (0, 0, 9), (3, -1, 5))):
        s.line([(0, 0, 4, .55), (x, y, z - 1, .55)], (150, 128, 82))
        s.bead((x, y, z), (1.2, 1.1, 1.9), (196, 170, 110))
        s.bead((x + .6, y - .6, z + .4), (.6, .6, 1.1), (54, 44, 40))
    for side in (-1, 1):
        s.line([(0, 0, 1, .6), (side * 3, 0, 2, .7)], STEM)
    return s


def nettle():
    s = Carving((13, 9, 15))
    for top, lean, y in ((13, 2, 0), (11, -3, 1), (9, 4, -1)):
        s.line([(0, y, 0, .75), (lean * .4, y, top * .6, .65), (lean, y, top, .5)], STEM)
        for k in range(3):
            z = 3 + k * 3 + (top - 9) * .4
            for side in (-1, 1):
                end = lean * z / top + side * 2.6
                s.face([(lean * z / top, z), (end, z + 1), (end + side * .5, z + 2), (lean * z / top, z + 1.6)], y, LEAF if k % 2 else (90, 132, 70))
                s.bead((end + side * .6, y, z + 2), (.5, .5, .5), (204, 220, 176))
    return s


def polypore():
    s = Carving((13, 11, 11))
    s.line([(-5, 0, 2, 2.2), (5, 0, 2, 2.2)], BIRCH)
    for x in (-4, -1, 3):
        s.box((x, -2, 3), (x + 1, -2, 3), BIRCH_MARK)
        s.box((x + 1, 2, 2), (x + 1, 2, 2), BIRCH_MARK)
    for (x, z, r) in ((-1, 6, 3.6), (2, 8.5, 2.6)):
        s.bead((x, -1, z), (r, r * .8, .95), (210, 192, 152))
        s.bead((x, -1.3, z + .6), (r * .8, r * .62, .5), (232, 220, 186))
        s.ring((x, -1, z - .5), (r, r * .8), .45, (154, 120, 82), True)
    s.line([(-1, 0, 4, .9), (-1, 0, 6, .8)], (180, 160, 120))
    return s


def saffron():
    s = Carving((11, 9, 13))
    for side in (-1, 0, 1):
        s.line([(side, 0, 0, .55), (side * 3, side, 6, .5), (side * 4, side, 8, .4)], LEAF)
    s.line([(0, 0, 0, .7), (0, 0, 6, .6)], STEM)
    for i in range(5):
        a = i * 2 * pi / 5
        s.line([(0, 0, 6, .7), (1.8 * cos(a), 1.8 * sin(a), 9, 1.1), (2.0 * cos(a), 2.0 * sin(a), 10, .6)], (148, 102, 188) if i % 2 else (124, 84, 168))
    for i in range(3):
        a = i * 2 * pi / 3 + .4
        s.line([(0, 0, 7, .5), (1.3 * cos(a), 1.3 * sin(a), 11, .55)], (226, 92, 44))
    s.bead((0, 0, 7.5), (.8, .8, .8), (236, 200, 92))
    return s


def prism_salt():
    s = Carving((11, 11, 11))
    s.bead((0, 0, 1), (4.5, 4, 1.4), (150, 140, 136))
    for (x, y, h, w), tone in (((0, 0, 7, 1.6), (238, 214, 222)), ((-3, 1, 5, 1.3), (226, 190, 204)),
                               ((3, -1, 4, 1.2), (246, 232, 236)), ((1, 3, 3, 1.0), (214, 176, 196))):
        s.box((x - w, y - w, 1), (x + w, y + w, h), tone)
        s.box((x - w + 1, y - w, h), (x + w - 1, y - w, h), (255, 246, 250))
    return s


def cipher_amber():
    # A clear amber nugget like Alpha's gem drops, with one dark glyph set into
    # the lit upper face so it is not mistaken for plain resin.
    s = Carving((9, 9, 8))
    s.bead((0, 0, 3), (3.6, 3.1, 3), AMBER)
    s.bead((-.6, -.6, 4.4), (2.2, 1.8, 1.6), AMBER_LIGHT)
    for (x, y) in ((-1, -1), (0, -1), (1, -1), (1, 0), (1, 1)):
        s.box((x, y, 5), (x, y, 5), (110, 46, 18))
    return s


def mirror_pearl():
    # An open shell, mauve outside and pale inside, holding one large pearl.
    s = Carving((11, 11, 9))
    s.bead((0, 0, 1), (4.6, 4, 1.4), (150, 110, 168))
    s.bead((0, 0, 2), (3.8, 3.2, .7), (232, 214, 236))
    s.bead((0, 3.4, 3.2), (4.2, .9, 2.6), (150, 110, 168))
    s.bead((0, 2.7, 3.2), (3.4, .5, 2.1), (232, 214, 236))
    for x in (-2, 0, 2):
        s.line([(x * .5, 4, 1.5, .45), (x * 1.4, 4, 5.5, .45)], (118, 82, 140))
    s.bead((0, -.6, 3.8), (2.2, 2.2, 2.1), (246, 246, 250))
    s.bead((-.7, -1.5, 5), (.7, .6, .6), (255, 255, 255))
    return s


def blind_morel():
    # Alpha's mushroom is a saturated cap on a short pale stem. The morel keeps
    # that read: a tall honey cap pitted with dark cells on a cream stem.
    s = Carving((9, 9, 12))
    s.box((-1, -1, 0), (1, 1, 4), (236, 222, 186))
    s.bead((0, 0, 7.5), (2.9, 2.9, 4), (196, 132, 62))
    for z in (5, 7, 9):
        for i in range(4):
            a = i * pi / 2 + (z // 2) * pi / 4
            s.box((round(2.6 * cos(a)), round(2.6 * sin(a)), z), (round(2.6 * cos(a)), round(2.6 * sin(a)), z), (96, 56, 30))
    s.bead((0, 0, 11), (1, 1, .6), (226, 168, 90))
    return s


def kiln_mica():
    s = Carving((13, 11, 9))
    for k, (dx, dy, tone) in enumerate(((0, 0, (126, 98, 74)), (1, -1, (176, 140, 94)), (-1, 1, (204, 174, 120)),
                                        (1, 0, (226, 206, 160)), (0, -1, (190, 170, 150)))):
        r = 4.4 - k * .55
        s.bead((dx, dy, 1 + k * 1.3), (r, r * .8, .55), tone)
        s.box((dx - 1, dy - round(r * .8), 1 + round(k * 1.3)), (dx + 1, dy - round(r * .8), 1 + round(k * 1.3)), (244, 232, 204))
    return s


def star_quartz():
    s = Carving((11, 11, 13))
    s.bead((0, 0, 2), (4.5, 4, 2.2), (72, 68, 80))
    for (x, y, top, lean), tone in (((0, 0, 11, 0), (226, 232, 240)), ((-2, 1, 8, -1.5), (204, 214, 228)),
                                   ((2, -1, 7, 1.5), (214, 222, 236)), ((1, 2, 6, .8), (190, 202, 220))):
        s.line([(x, y, 2, 1.25), (x + lean * .6, y, top - 1, 1.0), (x + lean, y, top, .4)], tone)
    for dx, dz in ((0, 0), (-1, 0), (1, 0), (0, -1), (0, 1)):
        s.box((dx, -1, 6 + dz), (dx, -1, 6 + dz), (255, 244, 176))
    return s


MODELS = (("roadside-vervain", vervain, (11, 9, 15)), ("amber-resin", resin, (13, 11, 9)),
          ("larkspur-seed", larkspur, (11, 9, 11)), ("wind-nettle", nettle, (13, 9, 15)),
          ("birch-polypore", polypore, (13, 11, 11)), ("marsh-saffron", saffron, (11, 9, 13)),
          ("prism-salt", prism_salt, (11, 11, 11)), ("cipher-amber", cipher_amber, (9, 9, 8)),
          ("mirror-pearl", mirror_pearl, (11, 11, 9)), ("blind-morel", blind_morel, (9, 9, 12)),
          ("kiln-mica", kiln_mica, (13, 11, 9)), ("star-quartz", star_quartz, (11, 11, 13)))


def generate(folder):
    folder.mkdir(parents=True, exist_ok=True)
    for n, (name, sculpt, dims) in enumerate(MODELS):
        alpha_cub(PREFIX + name + ".cub", dims, sculpt().paint, folder)


if __name__ == "__main__":
    generate(runtime_path("zz-nova-fieldcraft") / "models")
