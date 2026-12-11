"""Alpine (70-79), dryland (80-89) and underground (0-59) field species bodies.

Each species is a kit builder (field_bodies_kits.py) with its own palette and
silhouette choices, or a bespoke builder for rigs used once. See field_bodies.py.
"""
import math
from field_bodies import EYE, WHITE, shade
from field_bodies_kits import (amphibian, bat, beetle, bird, box_of, crawler, crustacean, eyes, flyer, mix, part,
                               pattern, quad, rodent, shell, slime)

ICE, ICE_D, FROST = (150, 220, 255), (80, 150, 220), (235, 250, 255)
GOLD, BRASS, COPPER, IRON = (255, 200, 40), (214, 156, 40), (200, 110, 50), (110, 110, 120)
EMBER, ASH, SOOT = (255, 120, 20), (150, 146, 140), (50, 46, 46)
INK, VELLUM, WAX = (30, 26, 50), (236, 222, 180), (200, 20, 30)


# ------------------------------------------------------------------ bespoke single rigs
def cathedral_rockling(slug):
    STONE, STONE_D, GEODE, GLOW = (150, 140, 160), (100, 92, 112), (190, 110, 255), (240, 200, 255)
    h = part("rockling", "head")
    for z in range(0, 12):
        r = 6.0 - (z > 8) * (z - 8) * .9
        h.bead((6.5, 5.5, z), (r, 5.0, .6), STONE)
    h.recolor(lambda x, y, z: (x + z) % 4 == 0 and h.surface(x, y, z), STONE_D)
    # an open geode arch in the front with crystal spires inside, and spires on top
    h.bead((6.5, 9.5, 6), (3.0, 2.6, 4.0), None)
    for x, zt in ((5, 9), (8, 8), (6.5, 10)):
        h.line([(x, 8.5, 2, .8), (x, 8.5, zt, .5)], GEODE)
    h.put(6, 8, 6, GLOW); h.put(7, 8, 5, GLOW)
    for x, y, zt in ((3, 4, 15), (10, 5, 14), (6.5, 3, 15), (6.5, 7, 13)):
        h.line([(x, y, 11, 1.0), (x, y, zt, .5)], GEODE if zt % 2 else STONE)
    eyes(h, (4, 9), 11, 10, GLOW)
    h.save("body-%s-head.cub" % slug)
    a = part("rockling", "hand")
    a.bead((3, 4, 3), (2.8, 3.4, 2.4), STONE)
    a.line([(3, 6, 3, 1.0), (3, 7.5, 5, .6)], GEODE)
    a.save("body-%s-hand.cub" % slug)
    f = part("rockling", "foot")
    f.bead((3, 4, 1.8), (3.0, 4.0, 1.8), STONE_D)
    f.save("body-%s-foot.cub" % slug)


def golem_body(rig, slug, s):
    main, dark, trim, core = s["stone"]
    h = part(rig, "head")
    c, r, _ = box_of(rig, "head")
    if s.get("press"):
        h.box((4, 4, 3), (13, 13, 14), main)
        h.box((3, 5, 12), (14, 12, 15), dark)
        h.box((6, 13, 7), (11, 13, 9), core)  # furnace slot
        for x in (4, 13):
            for z in (5, 10):
                h.put(x, 13, z, trim)
    else:
        h.bead(c, (r[0] * .9, r[1] * .85, r[2] * .9), main)
        h.recolor(lambda x, y, z: h.surface(x, y, z) and (x * 3 + z) % 5 == 0, dark)
        h.recolor(lambda x, y, z: h.surface(x, y, z) and z >= c[2] + r[2] * .5 and (x + y) % 3 == 0, trim)
        eyes(h, (round(c[0] - 3), round(c[0] + 3)), round(c[1] + r[1] * .8), round(c[2] + 1), core)
    h.save("body-%s-head.cub" % slug)
    b = part(rig, "body")
    c, r, _ = box_of(rig, "body")
    if s.get("press"):
        b.box((2, 1, 5), (13, 9, 18), main)
        for z in (7, 11, 15):
            b.box((1, 0, z), (14, 10, z), dark)
        b.box((6, 10, 9), (9, 10, 13), core)
        b.line([(7.5, 5, 18, 1.4), (7.5, 5, 19, 1.2)], trim)
    else:
        b.bead(c, (r[0] * .95, r[1] * .9, r[2] * .95), main)
        b.recolor(lambda x, y, z: b.surface(x, y, z) and (x + 2 * z) % 6 == 0, dark)
        b.recolor(lambda x, y, z: b.surface(x, y, z) and z >= c[2] + r[2] * .4 and (x + y) % 4 == 0, trim)
        b.bead((c[0], r[1] * 2 - 1, c[2]), (2.0, 1.0, 2.0), core)
    b.save("body-%s-body.cub" % slug)
    hand = part(rig, "hand")
    hand.bead((3.5, 5, 3.5), (3.6, 5.4, 3.6), main)
    for x in (1, 3, 5):
        hand.bead((x + .5, 10.5, 3.5), (1.1, 1.0, 1.4), s.get("knuckle", trim))
    hand.save("body-%s-hand.cub" % slug)
    f = part(rig, "foot")
    f.box((0, 0, 0), (4, 5, 7), main)
    f.box((0, 4, 0), (4, 5, 1), dark)
    f.save("body-%s-foot.cub" % slug)
    sh = part(rig, "shoulder")
    sh.bead((3.5, 3.5, 3.5), (3.6, 3.6, 3.6), main)
    sh.recolor(lambda x, y, z: z >= 5, trim)
    sh.save("body-%s-shoulder.cub" % slug)


def walking_pollard(slug):
    BARK, BARK_D, BURL, SHOOT, LEAF, ROOT = (110, 96, 70), (78, 66, 50), (150, 110, 60), (120, 190, 60), (70, 200, 50), (90, 70, 50)
    h = part("plant", "head")
    h.bead((5.5, 5.5, 5), (4.8, 4.6, 5.0), BURL)
    h.recolor(lambda x, y, z: h.surface(x, y, z) and (x + y + z) % 3 == 0, BARK_D)
    for x, y in ((2, 3), (5, 2), (8, 4), (3, 8), (7, 8), (5.5, 5.5)):
        h.line([(x, y, 9, .7), (x + (x - 5.5) * .3, y + (y - 5.5) * .3, 15, .45)], SHOOT)
        h.put(round(x + (x - 5.5) * .3), round(y + (y - 5.5) * .3), 15, LEAF)
    eyes(h, (3, 8), 10, 5, (255, 210, 80))
    h.save("body-%s-head.cub" % slug)
    b = part("plant", "body")
    b.bead((6.5, 6.5, 3.5), (4.6, 4.6, 3.6), BARK)
    pattern(b, "stripes", BARK, BARK_D)
    b.save("body-%s-body.cub" % slug)
    a = part("plant", "hand")
    a.line([(3, 0, 2, 1.2), (3, 5, 2, 1.0), (3, 8, 3, .6)], BARK)
    a.put(3, 8, 3, LEAF); a.put(4, 7, 3, LEAF)
    a.save("body-%s-hand.cub" % slug)
    f = part("plant", "foot")
    for x, y in ((0, 7), (7, 7), (0, 0), (7, 1), (3.5, 7)):
        f.line([(3.5, 3.5, 4, 1.4), (x, y, 0, .6)], ROOT)
    f.save("body-%s-foot.cub" % slug)


def quilljaw_scribe(slug):
    HIDE, BELLY, QUILL, TIP, INKC = (70, 66, 72), (160, 150, 140), (40, 40, 46), (230, 230, 220), (40, 40, 140)
    b = part("porcupine", "body")
    b.bead((5.5, 8.5, 5), (5.2, 8.0, 4.8), HIDE)
    b.bead((5.5, 9, 2.5), (4.4, 7.0, 2.4), BELLY, only=lambda x, y, z: z < 3)
    b.bead((5.5, 15.5, 4.5), (3.2, 3.4, 3.0), BELLY)
    b.line([(5.5, 16, 4, 1.8), (5.5, 19, 3.5, .9)], BELLY)
    b.put(5, 19, 4, EYE); b.put(6, 19, 4, EYE)
    eyes(b, (3, 8), 17, 6)
    # basalt pens: long straight quills raked back, white nibs dipped in blue ink
    for x in (1.5, 3.5, 5.5, 7.5, 9.5):
        for y in (4, 8, 12):
            top = (x * 3 + y) % 3
            b.line([(x, y, 6, .7), (x + (x - 5.5) * .2, y - 3, 12 + top, .45)], QUILL)
            b.put(round(x + (x - 5.5) * .2), y - 3, 12 + top, TIP if (x + y) % 2 else INKC)
    b.save("body-%s-body.cub" % slug)
    f = part("porcupine", "foot")
    f.bead((3.5, 5.5, 2.5), (3.3, 4.6, 2.6), HIDE)
    f.save("body-%s-foot.cub" % slug)


def pika_like(slug, fur, dark, claw, ears="round", tips=None):
    b = part("bunny", "body")
    b.bead((5.5, 8, 5), (5.3, 7.2, 5), fur)
    b.bead((5.5, 13.5, 5.5), (4.6, 4.4, 4.4), fur)
    b.recolor(lambda x, y, z: z >= 8 and y < 12, dark)
    b.bead((5.5, 15, 3.5), (3, 3, 2.4), WHITE)
    for x in (2.5, 8.5):
        if ears == "long":
            b.line([(x, 12, 9, 1.2), (x + (-.5 if x < 5 else .5), 10, 13.3, 1.0)], fur)
            b.put(round(x + (-.5 if x < 5 else .5)), 10, 13, tips or dark)
        else:
            b.bead((x, 12.5, 10), (1.8, .8, 1.8), dark)
    b.put(5, 18, 5, (226, 110, 130)); b.put(6, 18, 5, (226, 110, 130))
    eyes(b, (3, 8), 17, 6)
    b.save("body-%s-body.cub" % slug)
    f = part("bunny", "foot")
    f.bead((3.5, 6, 2), (2.8, 4, 2.1), dark)
    for x in (2, 3, 4, 5):
        f.line([(x, 9, 1, .5), (x, 11, 0, .5)], claw)
    f.save("body-%s-foot.cub" % slug)


def coffinwood_monitor(slug):
    WOOD, WOOD_D, RIB, EYE_Y = (110, 80, 50), (70, 50, 32), (236, 226, 200), (255, 200, 40)
    h = part("crocodile", "head")
    h.bead((5.5, 6, 4), (4.4, 5.0, 3.4), WOOD)
    h.line([(5.5, 9, 3.5, 3.0), (5.5, 16, 3, 1.6)], WOOD)
    pattern(h, "stripes", WOOD, WOOD_D)
    eyes(h, (3, 8), 9, 6, EYE_Y)
    h.line([(5.5, 16, 2.5, .5), (5.5, 16, 2.5, .5)], (200, 60, 60))
    h.save("body-%s-head.cub" % slug)
    b = part("crocodile", "body")
    b.bead((3.5, 10.5, 2.5), (3.6, 10.6, 2.6), WOOD)
    pattern(b, "stripes", WOOD, WOOD_D)
    for y in range(4, 19, 3):  # fossil ribs showing through the back
        for x in (1, 2, 5, 6):
            b.put(x, y, 4, RIB)
        b.put(3, y, 5, RIB); b.put(4, y, 5, RIB)
    b.save("body-%s-body.cub" % slug)
    for name in ("hand", "foot"):
        l = part("crocodile", name)
        l.box((1, 1, 0), (3, 4, 3), WOOD_D)
        for x in (0, 2, 4):
            l.put(x, 5, 0, RIB)
        l.save("body-%s-%s.cub" % (slug, name))


def weirback_saurian(slug):
    SCALE, SCALE_D, PLANK, PLANK_D, BELLY = (60, 120, 110), (36, 80, 74), (160, 120, 70), (110, 80, 44), (190, 210, 160)
    h = part("saurian", "head")
    h.bead((4.5, 6, 5), (4.0, 4.6, 4.0), SCALE)
    h.line([(4.5, 9, 4, 2.6), (4.5, 13, 3.5, 1.6)], SCALE)
    h.recolor(lambda x, y, z: z <= 2, BELLY)
    eyes(h, (2, 7), 9, 7, (255, 220, 60))
    for x in (3, 6):  # weir teeth
        h.put(x, 13, 2, WHITE)
    h.save("body-%s-head.cub" % slug)
    b = part("saurian", "body")
    b.bead((8, 8, 4.5), (7.6, 7.8, 4.4), SCALE)
    b.recolor(lambda x, y, z: z <= 1, BELLY)
    for x in range(2, 15, 3):  # plank weir boards along the back
        b.box((x, 2, 8), (x + 1, 14, 9), PLANK if x % 2 else PLANK_D)
    b.save("body-%s-body.cub" % slug)
    f = part("saurian", "foot")
    f.bead((3.5, 4, 4), (3.0, 3.4, 4.0), SCALE_D)
    f.box((1, 1, 0), (6, 8, 1), SCALE)
    f.save("body-%s-foot.cub" % slug)
    t = part("saurian", "tail")
    t.line([(4, 13, 4, 3.2), (4, 6, 3, 2.2), (4, 0, 2, 1.0)], SCALE)
    t.line([(4, 12, 6.5, .8), (4, 3, 4.5, .6)], PLANK)
    t.save("body-%s-tail.cub" % slug)


def spore_chimney(slug):
    STALK, CAP, GILL, SPORE, FOOT = (220, 200, 170), (150, 70, 40), (110, 50, 30), (250, 230, 140), (120, 90, 60)
    b = part("devourer", "body")
    b.bead((6.5, 5.5, 2.5), (6.4, 5.4, 2.6), CAP)
    for z in range(2, 10):
        r = 3.0 - z * .12
        b.bead((6.5, 5.5, z), (r, r, .6), STALK)
    b.bead((6.5, 5.5, 9), (1.8, 1.8, .8), None)  # open chimney mouth
    for (x, y, z) in list(b):
        if z <= 2 and b.surface(x, y, z) and (x + y) % 2 == 0:
            b[x, y, z] = GILL
    for x, y, z in ((5, 5, 9), (7, 6, 9), (6, 4, 9)):
        b.put(x, y, z, SPORE)
    eyes(b, (4, 9), 11, 2, (255, 230, 120))
    b.save("body-%s-body.cub" % slug)
    f = part("devourer", "foot")
    f.box((0, 0, 0), (3, 4, 2), FOOT)
    f.save("body-%s-foot.cub" % slug)


def candle_wight(slug):
    WAX_C, WAX_D, DRIP, FLAME, FLAME_C, WICK = (240, 232, 200), (200, 190, 150), (255, 250, 230), (255, 160, 20), (255, 250, 160), (40, 30, 20)
    h = part("frightener", "head")
    for z in range(0, 18):
        r = 4.6 - max(0, 4 - z) * .5
        h.bead((5.5, 5, z), (r, r * .9, .6), WAX_C)
    for x, y, zb in ((1, 5, 6), (10, 4, 9), (4, 9, 4), (8, 9, 7)):
        h.line([(x, y, 17, .7), (x, y, zb, .6)], DRIP)
    h.recolor(lambda x, y, z: h.surface(x, y, z) and (x + z) % 5 == 0, WAX_D)
    for x in (3.5, 7.5):
        h.box((round(x) - 1, 9, 11), (round(x), 9, 12), EYE)
    h.box((4, 9, 7), (7, 9, 8), EYE)
    h.line([(5.5, 5, 18, .5), (5.5, 5, 19, .5)], WICK)
    h.save("body-%s-head.cub" % slug)
    hair = part("frightener", "hair")
    hair.bead((5.5, 5, 20), (1.6, 1.6, 1.8), FLAME)
    hair.put(5, 5, 20, FLAME_C); hair.put(6, 5, 21, FLAME_C)
    hair.save("body-%s-hair.cub" % slug)


def agave_runner(slug):
    LEAF, LEAF_D, POD, LEG, EYE_C = (110, 170, 120), (70, 120, 90), (220, 170, 60), (200, 140, 60), (40, 30, 20)
    b = part("desertrunner", "body")
    b.bead((6.5, 8, 6), (5.0, 6.4, 4.6), LEAF)
    # agave rosette: sharp leaves fanning back and up from the body
    for a in range(7):
        ang = math.pi * (.15 + .7 * a / 6)
        x = 6.5 + 6 * math.cos(ang)
        b.line([(6.5, 5, 7, 1.2), (x, 0.5, 11 + (a % 2) * 2, .5)], LEAF_D if a % 2 else LEAF)
    b.bead((6.5, 13, 9), (2.6, 2.6, 2.6), LEAF)
    b.line([(6.5, 14.5, 9, 1.0), (6.5, 15.5, 8.5, .6)], POD)
    eyes(b, (5, 8), 14, 10, EYE_C)
    b.bead((6.5, 9, 11.5), (1.6, 1.6, 1.6), POD)  # the seedpod
    b.save("body-%s-body.cub" % slug)
    f = part("desertrunner", "foot")
    f.box((1, 3, 2), (1, 3, 10), LEG)
    for x, y in ((0, 6), (1, 6), (2, 6), (1, 0)):
        f.line([(1, 3, 1, .5), (x, y, 0, .5)], LEG)
    f.save("body-%s-foot.cub" % slug)


def glassdune_warden(slug):
    GLASS, GLASS_D, SAND, HEART, HEART_C = (200, 230, 220), (120, 170, 170), (220, 180, 110), (255, 120, 40), (255, 240, 160)
    h = part("sandhorror", "head")
    for z in range(0, 19):
        r = 4.8 - abs(z - 9) * .15
        h.bead((5.5, 5, z), (r, r * .85, .6), SAND if z < 5 else GLASS)
    h.recolor(lambda x, y, z: h.surface(x, y, z) and z >= 5 and (x + z) % 4 == 0, GLASS_D)
    for x, y in ((2, 3), (9, 4), (5.5, 1)):  # fulgurite branches
        h.line([(x, y, 14, .8), (x + (x - 5.5) * .4, y - 1, 19, .5)], GLASS_D)
    h.bead((5.5, 8.5, 10), (1.8, 1.0, 1.8), HEART)
    h.put(5, 9, 10, HEART_C); h.put(6, 9, 11, HEART_C)
    eyes(h, (3, 8), 9, 15, HEART)
    h.save("body-%s-head.cub" % slug)
    a = part("sandhorror", "hand")
    a.bead((3.5, 5, 3.5), (3.2, 5.0, 3.2), GLASS)
    for x in (1, 3, 5):
        a.line([(x + .5, 9, 3.5, .8), (x + .5, 11, 3, .5)], GLASS_D)
    a.save("body-%s-hand.cub" % slug)


def spectral_koi_body(out):
    """The live koi on a Veil night: a blue-white ghost recolour of the koi body and tail."""
    import struct
    from pathlib import Path
    root = Path(__file__).resolve().parents[1] / "additions" / "zz-nova-fieldcraft" / "models"
    for part_name in ("body", "tail"):
        data = (root / ("z" * 10 + "-angling-koi-%s.cub" % part_name)).read_bytes()
        w, d, h = struct.unpack_from("<3i", data)
        res = bytearray(data[:12])
        for rgb in struct.iter_unpack("3B", data[12:12 + 3 * w * d * h]):
            if not any(rgb):
                res += bytes(3)
                continue
            r, g, b = rgb
            lum = (r * .3 + g * .59 + b * .11) / 255
            if lum < .3:
                c = (120, 255, 255)
            elif r > g + 60:
                c = (150, 170, 255)
            else:
                c = mix((110, 170, 230), (236, 250, 255), min(1, max(0, (lum - .4) / .55)))
            res += bytes(c)
        (out / ("body-spectral-koi-%s.cub" % part_name)).write_bytes(bytes(res))


# ------------------------------------------------------------------ species table
def K(fn, rig, spec):
    return lambda slug: fn(rig, slug, spec)


SPECS = {
    # ---- alpine
    70: ("rimejaw-grub", "barkbeetle", K(beetle, "barkbeetle", dict(shell=((176, 214, 236), (110, 160, 200), FROST), form="grub", snout="mandible", tip=ICE, extras=[("spikes", ICE)], eye=(40, 80, 140)))),
    71: ("driftbelly-yak", "sheep", K(quad, "sheep", dict(coat=((150, 112, 80), (96, 70, 50), (230, 224, 210)), horns="long", horn=(240, 230, 200), back="shag", pattern="saddle", accent=(236, 230, 220), ears="droop", snout=.4, shag_legs=True, hooves=True, paw=(40, 34, 30)))),
    72: ("cornice-pika", "bunny", lambda slug: pika_like(slug, (236, 240, 246), (170, 190, 210), ICE)),
    73: ("snowmelt-kite", "owl", K(bird, "owl", dict(plume=((240, 244, 250), (150, 170, 196), WHITE), face=(250, 250, 255), eye=(255, 170, 0), eye_ring=(70, 80, 110), beak=(250, 200, 60), extras=[("hook", 0)]))),
    74: ("splitpeak-ibex", "alpaca", K(quad, "alpaca", dict(coat=((170, 160, 146), (110, 100, 90), (236, 230, 220)), horns="sweep", horn=(120, 100, 80), pattern="saddle", accent=(90, 80, 70), hooves=True, paw=(40, 36, 32), head_extras=[("beard", (236, 230, 220))]))),
    75: ("cloudtail-grouse", "chicken", K(bird, "chicken", dict(plume=((236, 236, 240), (176, 176, 186), WHITE), beak=(60, 50, 40), leg=(236, 236, 230), bill=1.2, extras=[("brow", (230, 30, 30)), ("berries", (200, 20, 60))]))),
    76: ("avalanche-raven", "crow", K(bird, "crow", dict(plume=((44, 44, 60), (24, 24, 34), (90, 90, 110)), beak=(30, 30, 36), leg=(40, 40, 44), bill=3.5, tip=FROST, extras=[("mantle", FROST)]))),
    77: ("frostwell-hare", "bunny", lambda slug: pika_like(slug, (246, 248, 252), (200, 214, 230), FROST, ears="long", tips=ICE_D)),
    78: ("blueice-marten", "scottie", K(quad, "scottie", dict(coat=((120, 150, 200), (70, 90, 140), (236, 244, 255)), ears="round", snout=.5, tail="bushy", tail_tip=FROST, pattern="saddle", accent=(80, 100, 160), head_extras=[("blaze", FROST)]))),
    79: ("glacier-knuckler", "snowgolem", lambda slug: golem_body("snowgolem", slug, dict(stone=(ICE, ICE_D, FROST, (60, 200, 255)), knuckle=FROST))),
    # ---- dryland
    80: ("ochre-dune-borer", "snoutbeetle", K(beetle, "snoutbeetle", dict(shell=((214, 140, 50), (150, 90, 30), (250, 200, 110)), snout="horn", tip=(80, 70, 60), pattern="stripes", accent=(160, 100, 40)))),
    81: ("sunplate-scarab", "lemonbeetle", K(beetle, "lemonbeetle", dict(shell=((40, 120, 90), (20, 70, 54), GOLD), snout="mandible", tip=GOLD, extras=[("gold", GOLD)], head=(30, 80, 60)))),
    82: ("saltpan-vole", "mole", K(rodent, "mole", dict(fur=((210, 196, 176), (150, 130, 110), (246, 246, 240)), ears="round", extras=[("crust", WHITE)], head_extras=[("crust", WHITE)], claw=WHITE))),
    83: ("thermal-kite", "seagull", K(bird, "seagull", dict(plume=((190, 80, 40), (120, 50, 26), (240, 200, 160)), beak=(250, 200, 60), leg=(250, 200, 60), bill=1.8, tip=(40, 30, 26), pattern="chevrons", accent=(140, 60, 30)))),
    84: ("mesa-kudu", "alpaca", K(quad, "alpaca", dict(coat=((176, 130, 90), (120, 84, 56), (246, 236, 220)), horns="spiral", horn=(70, 56, 44), pattern="stripes", accent=WHITE, hooves=True, paw=(40, 30, 24), head_extras=[("blaze", WHITE)]))),
    85: ("agave-runner", "desertrunner", agave_runner),
    86: ("whistling-locust", "hornet", K(flyer, "hornet", dict(body=((150, 170, 60), (90, 110, 30), (210, 220, 120)), form="cicada", eye=(200, 110, 40), wing=((220, 210, 160), (130, 110, 60)), wing_style="clear", stripes=(110, 120, 40)))),
    87: ("seepback-lizard", "spitter", K(crawler, "spitter", dict(skin=((200, 160, 90), (140, 100, 50), (240, 220, 170)), pattern="spots", accent=(140, 90, 40), extras=[("pouch", (80, 170, 220))]))),
    88: ("suncat", "panther", K(quad, "panther", dict(coat=((230, 180, 90), (170, 120, 50), (250, 236, 200)), ears="tuft", snout=.35, tail="tuft", tail_tip=(60, 40, 30), eye=(90, 200, 90)))),
    89: ("glassdune-warden", "sandhorror", glassdune_warden),
    # ---- underground: the worked stone (0-9)
    0: ("flintjaw-borer", "snoutbeetle", K(beetle, "snoutbeetle", dict(shell=((120, 120, 130), (76, 76, 86), (190, 190, 200)), snout="auger", tip=(230, 230, 240), pattern="plates", accent=(90, 90, 100)))),
    1: ("glasscoil-limpet", "turtle", K(lambda rig, slug, s: shell(slug, s), "turtle", dict(shell=((170, 230, 230), (100, 170, 180), WHITE), skin=((200, 190, 180), (160, 150, 140)), form="coil", snail=True, extras=[("glass", (220, 255, 255))]))),
    2: ("vein-mole", "mole", K(rodent, "mole", dict(fur=((70, 60, 70), (40, 34, 40), (120, 110, 120)), snout=1.6, ears="none", extras=[("veins", (255, 160, 40))], big_claws=True, claw=(255, 190, 80)))),
    3: ("chiming-pipistrelle", "bat", lambda slug: bat(slug, dict(fur=(120, 130, 160), dark=(70, 76, 100), wing=(150, 160, 200), bone=(80, 86, 120), ear=(170, 180, 220), extras=[("crystal_ears", (200, 240, 255))]))),
    4: ("faulthorn-ram", "sheep", K(quad, "sheep", dict(coat=((150, 146, 140), (100, 96, 92), (210, 206, 200)), horns="split", horn=(200, 180, 150), pattern="plates", accent=(110, 106, 100), ears="droop", snout=.4, hooves=True, paw=(50, 46, 44)))),
    5: ("saltglass-crawler", "crab", lambda slug: crustacean(slug, dict(shell=((236, 236, 240), (180, 186, 200), (250, 250, 255)), extras=[("crystals", (255, 180, 200))], claw=(220, 220, 240)))),
    6: ("mirror-cicada", "hornet", K(flyer, "hornet", dict(body=((60, 110, 70), (30, 60, 40), (150, 200, 140)), form="cicada", eye=(200, 30, 30), wing=((200, 220, 230), (120, 140, 150)), wing_style="mirror"))),
    7: ("quarry-lamprey", "spitter", K(crawler, "spitter", dict(skin=((110, 110, 120), (70, 70, 80), (170, 170, 176)), form="eel", pattern="bands", accent=(80, 80, 90)))),
    8: ("amethyst-prowler", "panther", K(quad, "panther", dict(coat=((120, 70, 160), (70, 40, 100), (180, 140, 220)), ears="point", snout=.35, tail="long", tail_tip=(220, 170, 255), back="crystals", back_color=(220, 170, 255), head_extras=[("facets", (200, 150, 250))], eye=(255, 230, 255)))),
    9: ("cathedral-rockling", "rockling", cathedral_rockling),
    # ---- the foundry (10-19)
    10: ("spindle-weevil", "barkbeetle", K(beetle, "barkbeetle", dict(shell=(BRASS, (150, 100, 24), (255, 220, 120)), form="weevil", snout="drill", tip=IRON, pattern="ridge", accent=(150, 100, 24)))),
    11: ("ratchet-scarab", "firebeetle", K(beetle, "firebeetle", dict(shell=(COPPER, (130, 70, 30), (250, 170, 90)), snout="mandible", tip=IRON, pattern="stripes", accent=(120, 64, 28), extras=[("spikes", IRON)]))),
    12: ("copperhead-ferret", "terrier", K(quad, "terrier", dict(coat=((200, 120, 60), (140, 80, 40), (240, 220, 190)), snout=.7, ears="round", tail="long", girth=.85, head_extras=[("whiskers", COPPER), ("mask", (90, 50, 30))], leg_thick=.8))),
    13: ("tinwing-swift", "crow", K(bird, "crow", dict(plume=((170, 176, 186), (100, 106, 120), (230, 234, 240)), beak=(40, 40, 46), leg=(40, 40, 46), bill=1.5, tip=WHITE, extras=[("fork", (100, 106, 120))]))),
    14: ("bellows-ox", "skullbull", K(quad, "skullbull", dict(coat=((96, 96, 104), (60, 60, 66), (150, 150, 156)), horns="long", horn=BRASS, horn_tips=(255, 220, 120), back="bellows", back_color=(140, 90, 50), back_trim=BRASS, hooves=True, paw=(40, 36, 36), tail="tuft"))),
    15: ("oilwell-slug", "slime", K(lambda rig, slug, s: slime(slug, s), "slime", dict(gel=((30, 30, 40), (16, 16, 22), (70, 70, 90)), eye=(255, 220, 60), extras=[("sheen", (120, 60, 200))], sheen2=(40, 160, 160)))),
    16: ("clockwork-hornet", "hornet", K(flyer, "hornet", dict(body=(BRASS, (130, 90, 20), (255, 220, 120)), stripes=(60, 50, 40), eye=(60, 200, 255), wing=((200, 200, 190), BRASS), wing_style="gear", gear=(150, 100, 30), extras=[("rivets", (90, 70, 40))]))),
    17: ("valve-spitter", "spitter", K(crawler, "spitter", dict(skin=((150, 110, 60), (90, 64, 34), (200, 170, 120)), form="tank", valve=BRASS))),
    18: ("latchfang-rat", "biter", K(rodent, "biter", dict(fur=((120, 116, 110), (76, 72, 68), (190, 180, 170)), snout=1.2, ears="round", ear=(220, 150, 150), head_extras=[("fangs", (220, 224, 230))], claw=(200, 200, 210)))),
    19: ("presswork-colossus", "golem", lambda slug: golem_body("golem", slug, dict(stone=(IRON, (70, 70, 80), BRASS, EMBER), press=True))),
    # ---- the locks and rivers (20-29)
    20: ("reedjaw-skipper", "frog", lambda slug: amphibian(slug, dict(skin=((100, 150, 60), (60, 90, 40), (220, 220, 160)), pattern="stripes", extras=[("barbs", (200, 170, 90))]))),
    21: ("lockpool-terrapin", "turtle", K(lambda rig, slug, s: shell(slug, s), "turtle", dict(shell=((60, 110, 110), (30, 70, 70), (130, 180, 170)), skin=((110, 140, 100), (70, 96, 64)), form="flat", extras=[("sluice", (140, 100, 60))]))),
    22: ("mudfin-burrower", "mole", K(rodent, "mole", dict(fur=((120, 90, 60), (80, 60, 40), (170, 140, 100)), snout=1.2, extras=[("fin", (70, 110, 130))], big_claws=True))),
    23: ("pearlwing-heron", "seagull", K(bird, "seagull", dict(plume=((240, 240, 246), (170, 180, 196), WHITE), beak=(250, 210, 60), leg=(60, 60, 60), bill=4.0, extras=[("crest", (180, 190, 210)), ("pearls", (250, 220, 240))]))),
    24: ("floodtusk-boar", "pig", K(quad, "pig", dict(coat=((80, 100, 120), (50, 66, 80), (150, 170, 180)), snout=.6, ears="point", head_extras=[("tusks", (250, 246, 226))], pattern="ridge", accent=(30, 40, 50), hooves=True, paw=(30, 30, 34)))),
    25: ("silverbank-cray", "crab", lambda slug: crustacean(slug, dict(shell=((176, 186, 200), (110, 120, 140), (230, 236, 246)), form="cray", extras=[("sheen", WHITE)], claw=(230, 120, 80)))),
    26: ("skipping-darner", "fly", K(flyer, "fly", dict(body=((200, 30, 30), (120, 16, 20), (255, 120, 90)), form="dragonfly", eye=(255, 200, 60), wing=((236, 220, 210), (160, 60, 50)), wing_style="clear"))),
    27: ("cistern-newt", "spitter", K(crawler, "spitter", dict(skin=((240, 120, 40), (170, 70, 20), (255, 210, 120)), extras=[("spots", (40, 30, 30))]))),
    28: ("ripple-lynx", "cat", K(quad, "cat", dict(coat=((110, 150, 170), (60, 90, 110), (220, 236, 240)), ears="tuft", snout=.35, pattern="bands", accent=(70, 110, 140), tail="short", eye=(120, 240, 255)))),
    29: ("weirback-saurian", "saurian", weirback_saurian),
    # ---- the old forest floors (30-39)
    30: ("burrjaw-antlion", "snoutbeetle", K(beetle, "snoutbeetle", dict(shell=((190, 160, 110), (130, 104, 70), (230, 210, 160)), form="mite", snout="mandible", tip=(80, 60, 40), extras=[("burrs", (110, 140, 50))]))),
    31: ("hollowbark-toad", "frog", lambda slug: amphibian(slug, dict(skin=((120, 90, 60), (80, 60, 40), (200, 180, 140)), eye=(255, 160, 0), extras=[("bark", (70, 52, 34)), ("warts", (90, 140, 50))]))),
    32: ("loam-shrew", "mole", K(rodent, "mole", dict(fur=((130, 96, 70), (90, 64, 46), (190, 160, 130)), snout=2.0, ears="round"))),
    33: ("grafted-nightjar", "owl", K(bird, "owl", dict(plume=((130, 110, 80), (80, 66, 50), (200, 180, 140)), face=(170, 150, 110), eye=(30, 30, 30), eye_ring=(250, 230, 180), extras=[("leaves", (80, 170, 40))]))),
    34: ("branchcrown-stag", "alpaca", K(quad, "alpaca", dict(coat=((120, 80, 50), (80, 52, 32), (220, 200, 170)), horns="branch", horn=(110, 80, 50), horn_tips=(80, 180, 40), hooves=True, paw=(40, 30, 24), head_extras=[("leaves", (80, 190, 40))]))),
    35: ("hearth-grub", "barkbeetle", K(beetle, "barkbeetle", dict(shell=((250, 190, 120), (200, 130, 70), (255, 230, 170)), form="grub", snout="mandible", tip=(120, 70, 30), extras=[("comb", (255, 200, 40))]))),
    36: ("canopy-glider", "squirrel", K(rodent, "squirrel", dict(fur=((150, 110, 60), (100, 70, 40), (236, 220, 190)), ears="tall", extras=[("sail", (190, 160, 90))]))),
    37: ("brierbell-toad", "spitter", K(crawler, "spitter", dict(skin=((120, 160, 70), (70, 110, 40), (220, 230, 160)), extras=[("bell", (230, 120, 200))]))),
    38: ("thicket-pouncer", "wolf", K(quad, "wolf", dict(coat=((100, 110, 60), (60, 70, 36), (190, 190, 140)), ears="point", snout=.6, tail="bushy", tail_tip=(140, 100, 50), back="burrs", back_color=(130, 90, 40), eye=(255, 220, 60)))),
    39: ("walking-pollard", "plant", walking_pollard),
    # ---- the kilns (40-49)
    40: ("ashbill-piercer", "firebeetle", K(beetle, "firebeetle", dict(shell=(ASH, (90, 86, 82), (200, 196, 190)), snout="bill", tip=(255, 170, 60), extras=[("glow", EMBER)]))),
    41: ("kilnback-snail", "turtle", K(lambda rig, slug, s: shell(slug, s), "turtle", dict(shell=((190, 100, 50), (130, 60, 30), (240, 170, 100)), skin=((170, 150, 130), (120, 100, 90)), form="coil", snail=True, extras=[("glaze", (220, 140, 60))], glaze2=(100, 50, 30)))),
    42: ("clinker-mole", "mole", K(rodent, "mole", dict(fur=(SOOT, (30, 28, 28), (90, 86, 84)), snout=1.4, extras=[("veins", EMBER)], big_claws=True, claw=(255, 140, 40)))),
    43: ("lantern-fruitbat", "bat", lambda slug: bat(slug, dict(fur=(200, 110, 40), dark=(120, 60, 20), wing=(150, 70, 40), bone=(90, 40, 20), belly=(240, 180, 90), extras=[("glow_belly", (255, 220, 100)), ("lamp", (255, 230, 120))]))),
    44: ("chimney-ram", "skullbull", K(quad, "skullbull", dict(coat=((70, 62, 60), (40, 36, 36), (130, 120, 116)), horns="curl", horn=(160, 120, 90), back="chimney", back_color=(160, 70, 40), hooves=True, paw=(30, 26, 26), tail="short", eye=(255, 140, 40)))),
    45: ("morel-belly", "slime", K(lambda rig, slug, s: slime(slug, s), "slime", dict(gel=((240, 150, 170), (190, 100, 120), (255, 210, 220)), extras=[("morel", (190, 140, 90))]))),
    46: ("ashvein-moth", "midge", K(flyer, "midge", dict(body=((140, 136, 130), (90, 86, 82), (200, 196, 190)), form="moth", eye=(255, 120, 40), wing=((160, 156, 150), (90, 86, 82)), wing_style="scale", eyespot=EMBER, extras=[("fur", (190, 186, 180))]))),
    47: ("corkcap-hopper", "frog", lambda slug: amphibian(slug, dict(skin=((160, 120, 80), (110, 80, 50), (230, 210, 170)), extras=[("cap", (190, 140, 90))], cap_spots=(240, 220, 170)))),
    48: ("sulphur-stoat", "raccoon", K(rodent, "raccoon", dict(fur=((230, 210, 60), (170, 150, 30), (250, 246, 200)), ears="round", head_extras=[("mask", (60, 50, 30))], extras=[("fleece", (250, 246, 210))]))),
    49: ("spore-chimney", "devourer", spore_chimney),
    # ---- the archive (50-59)
    50: ("quilljaw-scribe", "porcupine", quilljaw_scribe),
    51: ("coffinwood-monitor", "crocodile", coffinwood_monitor),
    52: ("graven-shrew", "mole", K(rodent, "mole", dict(fur=((150, 146, 150), (100, 96, 104), (200, 196, 200)), snout=1.8, head_extras=[("runes", (80, 200, 220))], extras=[("veins", (80, 200, 220))]))),
    53: ("belfry-vesper", "bat", lambda slug: bat(slug, dict(fur=(36, 32, 40), dark=(20, 18, 24), wing=VELLUM, bone=(120, 90, 60), script=INK, tattered=True))),
    54: ("obituary-auroch", "skullbull", K(quad, "skullbull", dict(coat=((30, 28, 32), (16, 14, 18), (70, 66, 72)), horns="long", horn=(20, 16, 14), horn_tips=WHITE, back="mark", back_color=WHITE, hooves=True, paw=(14, 12, 12), tail="tuft", eye=(200, 200, 220)))),
    55: ("parchment-mite", "snoutbeetle", K(beetle, "snoutbeetle", dict(shell=(VELLUM, (200, 180, 130), (250, 244, 220)), form="mite", snout="mandible", tip=(150, 100, 50), extras=[("ink", INK)]))),
    56: ("reliquary-wasp", "hornet", K(flyer, "hornet", dict(body=((40, 36, 30), (20, 18, 16), (90, 80, 60)), stripes=GOLD, eye=(200, 30, 30), wing=((240, 230, 200), (150, 120, 60)), wing_style="seal", seal=WAX))),
    57: ("ink-sac-polyp", "slime", K(lambda rig, slug, s: slime(slug, s), "slime", dict(gel=((40, 40, 120), (20, 20, 70), (120, 120, 220)), eye=(220, 220, 255), extras=[("tentacles", (60, 50, 150))]))),
    58: ("shadowcat", "panther", K(quad, "panther", dict(coat=((24, 20, 34), (12, 10, 18), (60, 50, 80)), ears="point", snout=.35, tail="long", tail_tip=(120, 80, 200), eye=(200, 120, 255), eye_glint=(255, 220, 255), pattern="dapple", accent=(50, 36, 80)))),
    59: ("candle-wight", "frightener", candle_wight),
}
