"""Wetland (60-69) field species bodies; see field_bodies.py for the conventions."""
import math
from field_bodies import EYE, new


def rushbill_reedhen():
    """A slate moorhen: red frontal shield, a long saw-edged bill, white undertail and reed plumes."""
    SLATE, SLATE_D, SHIELD, BILL, BILL_T, FLASH, LEG, REED = (70, 76, 110), (44, 48, 76), (226, 20, 30), (255, 210, 40), (255, 250, 150), (250, 250, 250), (170, 210, 40), (200, 170, 90)
    h = new("duckbill", "head")
    h.bead((5.5, 5.5, 5), (4.4, 4.6, 4.2), SLATE)
    h.box((5, 9, 5), (6, 10, 8), SHIELD)
    h.line([(5.5, 9, 4.5, 1.6), (5.5, 15, 4, .9)], BILL)
    for y in (11, 13):
        h.put(5, y, 3, BILL_T); h.put(6, y, 3, BILL_T)
    h.put(5, 15, 4, BILL_T); h.put(6, 15, 4, BILL_T)
    for x in (2, 9):
        h.put(x, 8, 6, (230, 30, 20)); h.put(x, 8, 7, EYE)
    h.save("body-rushbill-reedhen-head.cub")
    b = new("duckbill", "body")
    b.bead((4.5, 9, 4), (4.0, 7.2, 3.6), SLATE)
    b.recolor(lambda x, y, z: z >= 6, SLATE_D)
    for x in (1, 8):
        for y in range(5, 13):
            if (x, y, 5) in b:
                b[x, y, 5] = FLASH
    b.bead((4.5, 2.5, 5), (2.2, 1.6, 1.6), FLASH)
    b.save("body-rushbill-reedhen-body.cub")
    f = new("duckbill", "foot")
    f.box((3, 2, 1), (3, 3, 3), LEG)
    for x, y in ((1, 5), (3, 5), (5, 5), (3, 0)):
        f.line([(3, 3, 0, .5), (x, y, 0, .5)], LEG)
    f.save("body-rushbill-reedhen-foot.cub")
    t = new("duckbill", "tail")
    for x, top in ((0, 7), (1, 9), (2, 9), (3, 7)):
        t.line([(x, 3, 0, .5), (x, 1.5 + (x % 2), top, .5)], REED if x in (1, 2) else SLATE_D)
    t.save("body-rushbill-reedhen-tail.cub")


def bogbell_tortoise():
    """A peat tortoise under a tall bell of a shell, its crown grown over with moss and cotton-grass."""
    PEAT, PEAT_D, OCHRE, MOSS, COTTON, SKIN, SKIN_D, BEAK = (120, 74, 34), (80, 48, 22), (226, 160, 50), (70, 160, 30), (250, 250, 240), (140, 138, 92), (98, 96, 60), (70, 60, 40)
    b = new("turtle", "body")
    for z in range(0, 13):
        r = 9.6 - .55 * z if z > 2 else 9.8
        b.bead((10, 10, z), (r, r * .98, .6), PEAT)
    b.recolor(lambda x, y, z: z in (2, 3), OCHRE)
    b.recolor(lambda x, y, z: z in (7, 8) and (x + y) % 3 == 0, OCHRE)
    b.recolor(lambda x, y, z: z <= 1, PEAT_D)
    b.recolor(lambda x, y, z: z >= 11, MOSS)
    for x, y in ((8, 9), (12, 11), (10, 7), (9, 12)):
        b.put(x, y, 13, COTTON)
    b.save("body-bogbell-tortoise-body.cub")
    h = new("turtle", "head")
    h.line([(5.5, 2, 4, 2.6), (5.5, 7, 5, 2.4)], SKIN_D)
    h.bead((5.5, 9.5, 5.5), (3.6, 4.0, 3.4), SKIN)
    h.recolor(lambda x, y, z: z <= 3 and y > 7, SKIN_D)
    h.box((5, 13, 4), (6, 14, 5), BEAK)
    for x in (3, 8):
        h.put(x, 11, 7, EYE); h.put(x, 12, 7, (255, 220, 60))
    h.save("body-bogbell-tortoise-head.cub")
    f = new("turtle", "foot")
    f.bead((3.5, 4, 4.5), (3.2, 3.4, 4.4), SKIN_D)
    f.box((1, 1, 0), (6, 7, 1), SKIN)
    for x in (1, 3, 4, 6):
        f.put(x, 8, 0, (230, 220, 190))
    f.save("body-bogbell-tortoise-foot.cub")


def fen_nibbler():
    """A sleek mud-brown water vole with long orange incisors and a wet dark back."""
    FUR, BACK, BELLY, TOOTH, NOSE, EAR = (150, 96, 50), (86, 56, 34), (220, 186, 140), (255, 140, 20), (60, 34, 30), (200, 130, 110)
    b = new("bunny", "body")
    b.bead((5.5, 8, 4.5), (5.0, 8.0, 4.4), FUR)
    b.bead((5.5, 15, 5), (3.8, 4.0, 3.6), FUR)
    b.recolor(lambda x, y, z: z >= 7, BACK)
    b.recolor(lambda x, y, z: z <= 2, BELLY)
    b.box((5, 19, 3), (6, 19, 4), NOSE)
    b.box((5, 18, 1), (6, 19, 2), TOOTH)
    for x in (3, 8):
        b.put(x, 17, 6, EYE)
        b.bead((x, 13, 8), (1.0, .6, 1.0), EAR)
    for x in (2, 9):
        b.line([(x, 18, 4, .4), (x + (-2 if x < 5 else 2), 19, 4, .4)], (240, 240, 230))
    b.save("body-fen-nibbler-body.cub")
    f = new("bunny", "foot")
    f.bead((3.5, 6, 2), (2.6, 4.2, 2.0), BACK)
    for x in (1, 3, 4, 6):
        f.put(x, 10, 0, (90, 60, 40))
    f.save("body-fen-nibbler-foot.cub")


def hushwing_bittern():
    """A streaked reed-coloured bittern, neck straight up and bill to the sky, a reed plume on its crown."""
    BUFF, STREAK, CROWN, BILL, EYE_Y, LEG, PLUME = (214, 170, 100), (120, 80, 40), (60, 44, 30), (230, 200, 70), (255, 220, 0), (160, 180, 60), (240, 226, 180)
    h = new("peacock", "head")
    h.line([(6.5, 8, 9, 2.6), (6.5, 9, 18, 2.3), (6.5, 10, 26, 2.1), (6.5, 10.5, 31, 2.2)], BUFF)
    h.recolor(lambda x, y, z: x in (5, 8) and y >= 10 and z % 2 == 0, STREAK)
    h.bead((6.5, 10.5, 32), (2.4, 2.6, 2.2), BUFF)
    h.recolor(lambda x, y, z: z >= 33, CROWN)
    h.line([(6.5, 11.5, 32, 1.0), (6.5, 13.5, 35, .7), (6.5, 14.5, 37, .5)], BILL)
    for x in (4, 9):
        h.put(x, 12, 32, EYE_Y)
    h.line([(6.5, 9, 34, .6), (6.5, 6, 35, .5), (6.5, 4, 34.5, .5)], PLUME)
    h.save("body-hushwing-bittern-head.cub")
    b = new("peacock", "body")
    b.bead((14, 10, 11), (6.0, 7.5, 9.0), BUFF)
    b.recolor(lambda x, y, z: (x + z) % 3 == 0 and b.surface(x, y, z) and y < 14, STREAK)
    b.line([(14, 2, 10, 3.4), (14, 0, 6, 2.0)], STREAK)
    b.save("body-hushwing-bittern-body.cub")
    f = new("peacock", "foot")
    f.box((1, 3, 2), (1, 3, 10), LEG)
    for x, y in ((0, 6), (1, 6), (2, 6), (1, 0)):
        f.line([(1, 3, 1, .5), (x, y, 0, .5)], LEG)
    f.save("body-hushwing-bittern-foot.cub")


def marshlight_hart():
    """A pale fen deer whose tines end in blue-green bog lights; a moss beard at the throat."""
    HIDE, HIDE_D, BEARD, NOSE, TINE, GLOW, GLOW_C, HOOF = (170, 176, 150), (110, 116, 96), (70, 140, 50), (40, 40, 40), (200, 196, 170), (60, 255, 200), (220, 255, 250), (40, 40, 36)
    h = new("alpaca", "head")
    h.line([(9.5, 4, 1, 2.8), (9.5, 6.5, 8, 2.5), (9.5, 8, 12, 2.4)], HIDE)
    h.bead((9.5, 8.5, 13.5), (3.0, 3.2, 2.8), HIDE)
    h.line([(9.5, 9, 13, 2.2), (9.5, 13, 12.5, 1.5)], HIDE)
    h.recolor(lambda x, y, z: y >= 12, HIDE_D)
    h.put(9, 14, 12, NOSE); h.put(10, 14, 12, NOSE)
    h.bead((9.5, 10, 10.5), (1.6, 1.4, 1.8), BEARD)
    for x in (7, 12):
        h.put(x, 10, 14, EYE)
        h.line([(x, 7, 15, .8), (x + (-2 if x < 9 else 2), 6, 16, .6)], HIDE_D)
    for s in (-1, 1):
        cx = 9.5 + s * 1.5
        h.line([(cx, 8, 16, .8), (cx + s * 2, 8, 19, .7), (cx + s * 2.5, 9, 22, .6)], TINE)
        h.line([(cx + s * 2, 8, 19, .6), (cx + s * 4.5, 7, 20.5, .5)], TINE)
        for p in ((cx + s * 2.5, 9, 21.5), (cx + s * 4.5, 7, 20.5)):
            h.bead(p, (1.0, 1.0, 1.0), GLOW)
            h.put(round(p[0]), round(p[1]), round(p[2]), GLOW_C)
    h.save("body-marshlight-hart-head.cub")
    b = new("alpaca", "body")
    b.bead((3.5, 7, 4), (3.6, 7.2, 3.6), HIDE)
    b.recolor(lambda x, y, z: z >= 6, HIDE_D)
    b.recolor(lambda x, y, z: z >= 5 and (x + y) % 5 == 0, BEARD)
    b.save("body-marshlight-hart-body.cub")
    for part in ("hand", "foot"):
        p = new("alpaca", part)
        p.box((2, 1, 2), (4, 3, 7), HIDE_D)
        p.box((2, 1, 0), (4, 3, 1), HOOF)
        p.save("body-marshlight-hart-%s.cub" % part)


def rushwater_cray():
    """A river crayfish: a long jointed olive shell, a fanned tail and two long pincers."""
    SHELL, SHELL_D, JOINT, CLAW, CLAW_T, STALK = (90, 110, 60), (56, 70, 40), (200, 120, 50), (110, 130, 70), (230, 100, 40), (40, 40, 30)
    b = new("crab", "body")
    b.bead((6.5, 8.5, 5), (5.2, 4.6, 4.2), SHELL)
    for i, y in enumerate((4.5, 3.2, 2, .8)):
        b.bead((6.5, y, 4.4 - i * .6), (4.4 - i * .6, 1.0, 3.2 - i * .4), SHELL_D if i % 2 else SHELL)
    for x in (3, 6.5, 10):
        b.line([(6.5, 1, 2.5, .6), (x, 0, 2, .6)], JOINT)
    b.recolor(lambda x, y, z: z <= 1, JOINT)
    b.save("body-rushwater-cray-body.cub")
    h = new("crab", "head")
    h.bead((4.5, 5, 3), (2.6, 2.0, 2.0), SHELL)
    for x in (2, 7):
        h.line([(x, 6, 4, .5), (x, 6, 6, .5)], STALK)
        h.put(x, 6, 7, EYE)
        h.line([(x, 7, 3, .4), (x + (-2 if x < 4 else 2), 9, 7, .4), (x + (-2 if x < 4 else 2), 9, 9, .4)], JOINT)
    h.save("body-rushwater-cray-head.cub")
    c = new("crab", "hand")
    c.line([(3, 0, 2, 1.4), (3, 4, 2, 1.7)], CLAW)
    c.line([(2, 5, 2, 1.0), (1.5, 8, 2, .7)], CLAW)
    c.line([(4.5, 5, 2, .9), (5, 8, 2, .6)], CLAW_T)
    c.save("body-rushwater-cray-hand.cub")
    f = new("crab", "foot")
    f.line([(1, 0, 5, .6), (1, 4, 4, .6), (1, 8, 0, .5)], SHELL_D)
    f.save("body-rushwater-cray-foot.cub")


def fen_needlefly():
    """A damselfly: a long teal needle of a body, turquoise eyes and clear wings with a dark spot."""
    TEAL, TEAL_D, RING, EYES, EYES_D, PANE, VEIN, SPOT = (40, 200, 220), (20, 110, 150), (20, 30, 40), (80, 255, 230), (0, 150, 150), (220, 250, 255), (150, 180, 200), (30, 40, 60)
    h = new("mosquito", "head")
    h.bead((5.5, 7, 7), (2.0, 2.2, 2.0), TEAL_D)
    for x in (3, 8):
        h.bead((x, 7.5, 7.5), (1.6, 1.6, 1.6), EYES)
        h.put(x, 9, 8, EYES_D)
    h.save("body-fen-needlefly-head.cub")
    b = new("mosquito", "body")
    b.bead((5, 5, 13), (2.4, 2.4, 2.6), TEAL)
    b.line([(5, 5, 11, 1.5), (5, 5, 1, .9)], TEAL)
    b.recolor(lambda x, y, z: z < 10 and z % 3 == 0, RING)
    b.save("body-fen-needlefly-body.cub")
    f = new("mosquito", "foot")
    for y, z in ((1, 5), (2, 4), (3, 3), (4, 2), (5, 1), (6, 0)):
        f.put(0, y, z, RING)
    f.save("body-fen-needlefly-foot.cub")
    w = new("mosquito", "wing")
    for y in range(12):
        width = 3 if y < 2 or y >= 10 else 4
        for x in range(2, 2 + width + 1):
            w.put(x, y, 0, VEIN if x in (2, 2 + width) or y % 4 == 0 else PANE)
    w.put(4, 10, 0, SPOT); w.put(5, 10, 0, SPOT)
    w.save("body-fen-needlefly-wing.cub")


def marsh_pipefrog():
    """A striped reed frog with gold eyes and a round orange throat sac that pipes at dusk."""
    GREEN, STRIPE, BELLY, SAC, EYE_G, LEG = (60, 200, 40), (120, 80, 30), (240, 240, 170), (255, 140, 30), (255, 200, 0), (40, 150, 30)
    h = new("frog", "head")
    h.bead((5.5, 6, 4.5), (5.2, 5.4, 3.6), GREEN)
    h.recolor(lambda x, y, z: abs(x - 5.5) == 3.5 and z >= 4 and y < 9, STRIPE)
    h.recolor(lambda x, y, z: z <= 2 and y >= 4, BELLY)
    for x in (2.5, 8.5):
        h.bead((x, 8, 8), (1.8, 1.8, 1.8), EYE_G)
        h.put(round(x), 10, 8, EYE)
    h.bead((5.5, 10.5, 1.5), (2.6, 2.0, 1.8), SAC)
    h.save("body-marsh-pipefrog-head.cub")
    b = new("frog", "body")
    b.bead((6.5, 6.5, 4), (5.6, 5.6, 4.0), GREEN)
    b.recolor(lambda x, y, z: y >= 9 or z <= 1, BELLY)
    b.recolor(lambda x, y, z: x in (3, 10) and y < 8 and z >= 3, STRIPE)
    b.save("body-marsh-pipefrog-body.cub")
    f = new("frog", "foot")
    f.line([(3.5, 2, 6, 2.0), (3.5, 6, 3, 1.6), (3.5, 9, 1, 1.1)], LEG)
    for x in (1, 3, 4, 6):
        f.line([(3.5, 10, 0, .6), (x, 11, 0, .6)], GREEN)
    f.save("body-marsh-pipefrog-foot.cub")
    hand = new("frog", "hand")
    hand.line([(1.5, 0, 3, 1.0), (1.5, 4, 1, .8)], LEG)
    hand.put(0, 5, 0, GREEN); hand.put(3, 5, 0, GREEN)
    hand.save("body-marsh-pipefrog-hand.cub")


def alderback_lynx():
    """A tawny fen lynx with a saddle of grey-green alder bark, long cheek ruffs and a black-tipped bobtail."""
    COAT, COAT_D, BARK, BARK_D, RUFF, IRIS, NOSE = (214, 150, 70), (160, 100, 40), (120, 130, 100), (80, 90, 64), (250, 236, 210), (240, 220, 40), (220, 120, 120)
    h = new("cat", "head")
    h.bead((6.5, 5, 4.5), (5.6, 4.8, 4.0), COAT)
    for x in (1.5, 11.5):
        h.line([(x + (1 if x < 6 else -1), 6, 3, 1.6), (x, 7, 1, 1.2)], RUFF)
    for x in (2, 11):
        h.line([(x + (1 if x < 6 else -1), 3, 7.5, 1.2), (x, 3, 9, .5)], COAT_D)
        h.put(x, 3, 9, EYE)
    for x in (4, 9):
        h.put(x, 9, 5, IRIS); h.put(x, 9, 6, EYE)
    h.put(6, 10, 4, NOSE); h.put(7, 10, 4, NOSE)
    h.save("body-alderback-lynx-head.cub")
    b = new("cat", "body")
    b.bead((6.5, 7.5, 3.8), (3.8, 7.4, 3.6), COAT)
    b.recolor(lambda x, y, z: z >= 5 and 3 <= y <= 12, BARK)
    b.recolor(lambda x, y, z: z >= 5 and 3 <= y <= 12 and (y % 3 == 0 or x in (4, 9)), BARK_D)
    b.recolor(lambda x, y, z: z <= 1, RUFF)
    b.save("body-alderback-lynx-body.cub")
    for part in ("hand", "foot"):
        p = new("cat", part)
        p.box((2, 1, 1), (4, 4, 7), COAT)
        p.box((1, 1, 0), (5, 5, 1), COAT_D)
        p.save("body-alderback-lynx-%s.cub" % part)
    t = new("cat", "tail")
    t.line([(1.5, 4, 0, 1.2), (1.5, 3, 3, 1.1)], COAT)
    t.box((1, 2, 3), (2, 3, 4), EYE)
    t.save("body-alderback-lynx-tail.cub")


def fen_lantern():
    """A walking pitcher-bloom: a peat-amber lantern head glowing from inside, leaf arms and root feet."""
    AMBER, AMBER_D, GLOW, CORE, LIP, BULB, MOSS, LEAF, ROOT = (230, 130, 20), (160, 70, 10), (255, 220, 80), (255, 255, 200), (200, 40, 40), (110, 80, 40), (60, 150, 40), (70, 190, 40), (90, 60, 30)
    h = new("plant", "head")
    for z in range(0, 13):
        r = 2.4 + 2.8 * math.sin(math.pi * min(1, z / 11))
        h.bead((5.5, 5.5, z), (r, r, .6), AMBER)
    h.recolor(lambda x, y, z: z <= 3, AMBER_D)
    h.recolor(lambda x, y, z: 4 <= z <= 9 and (x + y + z) % 4 == 0 and h.surface(x, y, z), GLOW)
    # open mouth with the light inside
    h.bead((5.5, 5.5, 12), (2.2, 2.2, 2.0), None)
    h.recolor(lambda x, y, z: z >= 11, LIP)
    h.bead((5.5, 5.5, 10), (1.8, 1.8, 1.0), GLOW)
    h.put(5, 5, 11, CORE); h.put(6, 6, 11, CORE)
    for x, y in ((1, 9), (9, 3)):
        h.line([(5.5, 5.5, 13, .6), (x, y, 15, .5)], LEAF)
    for x in (3, 8):
        h.put(x, 10, 6, EYE)
    h.save("body-fen-lantern-head.cub")
    b = new("plant", "body")
    b.bead((6.5, 6.5, 3.5), (4.8, 5.0, 3.4), BULB)
    b.recolor(lambda x, y, z: z >= 5, MOSS)
    b.save("body-fen-lantern-body.cub")
    hand = new("plant", "hand")
    hand.line([(3, 0, 2, 1.0), (3, 4, 2, 1.6), (3, 8, 1, .5)], LEAF)
    hand.line([(3, 1, 2, .4), (3, 7, 1.5, .4)], MOSS)
    hand.save("body-fen-lantern-hand.cub")
    foot = new("plant", "foot")
    foot.bead((3.5, 3.5, 3.5), (2.0, 2.0, 3.0), BULB)
    for x, y in ((0, 7), (7, 7), (0, 0), (7, 1)):
        foot.line([(3.5, 3.5, 1, .9), (x, y, 0, .5)], ROOT)
    foot.save("body-fen-lantern-foot.cub")


SPECIES = {
    60: ("rushbill-reedhen", "duckbill", rushbill_reedhen),
    61: ("bogbell-tortoise", "turtle", bogbell_tortoise),
    62: ("fen-nibbler", "bunny", fen_nibbler),
    63: ("hushwing-bittern", "peacock", hushwing_bittern),
    64: ("marshlight-hart", "alpaca", marshlight_hart),
    65: ("rushwater-cray", "crab", rushwater_cray),
    66: ("fen-needlefly", "mosquito", fen_needlefly),
    67: ("marsh-pipefrog", "frog", marsh_pipefrog),
    68: ("alderback-lynx", "cat", alderback_lynx),
    69: ("fen-lantern", "plant", fen_lantern),
}
