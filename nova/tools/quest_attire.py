"""Socket-fitted clothing for the photographed Order, Empire, Pact, pirates and gnoll."""
import argparse
from pathlib import Path
from asset_paths import runtime_path
import struct

from grove_models import Cub


def aurus():
    gold, bronze, glint = (214, 166, 56), (157, 111, 43), (240, 200, 93)
    beard, tip = (204, 203, 186), (235, 232, 211)
    m = Cub(18, 16, 16)
    # The face occupies y=4..11. The circlet wraps behind the ears. A fork in
    # the beard leaves the Alpha mouth visible between the two braids.
    m.box(3, 3, 9, 12, 1, 2, bronze)
    for x in (3, 14):
        m.box(x, 4, 9, 1, 8, 2, gold)
        m.box(x, 8, 11, 1, 2, 2, glint)
    m.box(3, 12, 9, 12, 1, 2, gold)
    for x, height in ((3, 2), (6, 3), (9, 4), (12, 2)):
        m.box(x, 11, 11, 2, 2, height, gold)
        m.box(x, 12, 10 + height, 1, 1, 1, glint)
    for x in (3, 13):
        m.box(x, 9, 2, 2, 3, 4, beard)
    for x, z in ((4, 1), (6, 0), (10, 0), (12, 1)):
        m.box(x, 11, z, 2, 2, 3, beard)
        m.box(x, 12, z, 1, 1, 2, tip)
    return m


def warden():
    teal, blue, strand = (57, 108, 122), (78, 151, 160), (121, 184, 181)
    hair = Cub(18, 16, 20)
    # Four extra voxels of headroom move other parts up two grid units to
    # preserve their socket-relative position. The gold ring floats level.
    hair.cross_section(3, 4, 11, 12, 8, 3, blue)
    hair.box(4, 3, 5, 10, 2, 7, teal)
    for x in (3, 13):
        hair.box(x, 6, 5, 2, 3, 7, blue)
        hair.box(x, 7, 4, 1, 2, 4, strand)
    hair.box(6, 11, 10, 4, 2, 2, blue)
    halo = (236, 200, 83)
    for y in (3, 11):
        hair.box(5, y, 17, 8, 1, 1, halo)
    for x in (3, 14):
        hair.box(x, 5, 17, 1, 5, 1, halo)
    for x in (4, 13):
        for y in (4, 10):
            hair.box(x, y, 17, 1, 1, 1, halo)
    robe = Cub(12, 10, 14)
    linen, fold, piping = (222, 220, 201), (171, 183, 177), (187, 158, 81)
    robe.cross_section(2, 2, 4, 8, 6, 8, linen)
    robe.cross_section(1, 1, 1, 10, 8, 3, fold)
    robe.box(3, 8, 0, 3, 1, 4, linen)
    robe.box(7, 8, 1, 2, 1, 3, linen)
    for x in (3, 8):
        robe.box(x, 7, 7, 1, 1, 5, piping)
    robe.box(2, 2, 5, 8, 6, 1, piping)
    robe.box(6, 7, 4, 2, 1, 2, teal)
    return hair, robe


def cyphera():
    iron, rim, scarf = (69, 77, 83), (155, 158, 147), (51, 54, 57)
    lens, red = (91, 175, 190), (154, 57, 47)
    k = Cub(18, 16, 16)
    k.cross_section(3, 3, 9, 12, 9, 3, scarf)
    k.cross_section(5, 4, 12, 8, 7, 2, iron)
    k.box(4, 2, 4, 10, 2, 6, scarf)
    k.box(3, 3, 3, 2, 5, 7, iron)
    k.box(13, 3, 4, 2, 5, 6, iron)
    k.box(3, 12, 9, 12, 1, 2, rim)
    k.box(11, 12, 7, 3, 2, 3, iron)
    k.box(12, 13, 8, 1, 1, 1, lens)
    k.box(6, 1, 1, 4, 3, 5, scarf)
    k.box(6, 1, 6, 4, 2, 1, red)
    plate = Cub(12, 10, 12)
    plate.cross_section(2, 1, 0, 8, 7, 11, scarf)
    plate.cross_section(1, 1, 5, 10, 8, 5, iron)
    for x in (2, 7):
        plate.box(x, 8, 7, 3, 1, 2, rim)
    plate.box(5, 8, 5, 2, 1, 4, rim)
    plate.box(4, 1, 0, 4, 1, 8, red)
    plate.box(3, 7, 4, 2, 2, 2, red)
    return k, plate


def pact():
    hem, shadow, light = (32, 49, 49), (43, 62, 59), (65, 83, 73)
    cowl = Cub(18, 20, 18)
    cowl.cross_section(2, 3, 12, 14, 13, 2, shadow)
    cowl.cross_section(4, 4, 14, 10, 11, 2, shadow)
    cowl.box(5, 2, 4, 8, 3, 9, hem)
    for x in (2, 14):
        cowl.box(x, 5, 4, 2, 10, 9, shadow)
        cowl.box(x, 13, 3, 2, 3, 8, light)
    cowl.box(4, 15, 12, 10, 1, 1, light)
    habit = Cub(12, 10, 14)
    habit.cross_section(2, 1, 3, 8, 7, 10, hem)
    habit.cross_section(1, 1, 0, 10, 8, 4, shadow)
    for x, z in ((2, 10), (3, 9), (4, 8), (6, 7), (8, 8), (9, 10)):
        habit.box(x, 8, z, 1, 1, 1, (123, 173, 134))
    habit.box(5, 8, 5, 2, 1, 3, (85, 132, 103))
    habit.box(2, 0, 2, 2, 2, 7, light)
    return cowl, habit


def corsair(captain):
    dye, hem, knot = (160, 63, 41), (201, 87, 56), (119, 46, 37)
    kerchief = Cub(18, 20, 16)
    kerchief.cross_section(2, 4, 10, 14, 11, 2, dye)
    kerchief.cross_section(4, 5, 12, 10, 8, 2, dye)
    kerchief.box(3, 14, 9, 12, 2, 2, hem)
    kerchief.box(3, 2, 8, 3, 3, 3, knot)
    kerchief.box(2, 2, 5, 2, 2, 4, dye)
    kerchief.box(4, 1, 2, 2, 2, 6, hem)
    if captain:
        kerchief.box(4, 14, 6, 3, 2, 3, (53, 44, 40))
        kerchief.box(7, 14, 8, 3, 1, 1, (88, 65, 47))
    return kerchief


def raider_coat():
    m = Cub(12, 10, 12)
    navy, flax, leather = (60, 76, 77), (182, 172, 141), (100, 72, 49)
    m.cross_section(1, 1, 1, 10, 8, 10, navy)
    m.box(4, 8, 5, 4, 1, 6, flax)
    for x, z in ((2, 8), (4, 7), (6, 6), (8, 5)):
        m.box(x, 8, z, 2, 1, 2, leather)
    m.box(1, 1, 3, 10, 8, 2, (146, 65, 42))
    m.box(7, 8, 3, 2, 1, 2, (182, 144, 75))
    m.box(2, 0, 1, 3, 2, 3, leather)
    return m


def burial_hat():
    m = Cub(18, 22, 18)
    m.cross_section(1, 2, 12, 16, 16, 1, (126, 149, 139))
    m.cross_section(4, 4, 13, 10, 12, 2, (147, 169, 155))
    m.cross_section(5, 5, 15, 8, 10, 2, (167, 182, 164))
    m.box(4, 7, 14, 1, 5, 1, (98, 121, 112))
    m.box(1, 14, 12, 3, 2, 1, (0, 0, 0))
    return m


def pieces():
    hair, robe = warden()
    diadem, plate = cyphera()
    cowl, habit = pact()
    return {
        "pilgrim-crown": aurus(), "warden-hair": hair, "warden-robe": robe,
        "imperial-diadem": diadem, "imperial-plate": plate, "pact-cowl": cowl,
        "pact-habit": habit, "raider-kerchief": corsair(False), "captain-kerchief": corsair(True),
        "raider-coat": raider_coat(), "burial-hat": burial_hat(),
    }


def generate(directory):
    directory.mkdir(parents=True, exist_ok=True)
    for name, m in pieces().items():
        # New slots sort after every model saved by the released candidate.
        (directory / ("zzz-attire-" + name + ".cub")).write_bytes(struct.pack("<iii", m.w, m.d, m.h) + m.pixels)


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--out", type=Path, default=runtime_path("wollay-quests") / "models")
    generate(parser.parse_args().out)
