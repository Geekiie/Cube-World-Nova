"""Generate the cedar field rack, trail kettle, pet shelter and memento cloths."""
import argparse
from pathlib import Path

from asset_paths import runtime_path
from grove_models import Cub

PREFIX = "zzzzzzzzzzzzzz-camp-"
WOOD = (126, 84, 53)
GRAIN = (161, 115, 68)
END = (193, 148, 87)
SHADOW = (87, 63, 49)
CORD = (202, 169, 107)
IRON = (62, 72, 72)
RIM = (126, 138, 127)
COPPER = (178, 112, 66)
INK = (69, 102, 100)
TEAL = (99, 145, 133)
LINEN = (220, 205, 162)
BONE = (234, 221, 180)


def rack(fitted):
    m = Cub(36, 24, 18)
    for side in (6, 27):
        # The splayed trestles carry a padded yoke. The pin heads face outward.
        for z in range(9):
            for y in (4 + z // 3, 18 - z // 3):
                m.box(side, y, z, 3, 2, 1, WOOD)
        m.box(side - 1, 6, 8, 5, 12, 2, GRAIN)
        m.box(side, 8, 10, 3, 8, 1, CORD)
        m.box(side - 1, 5, 7, 1, 1, 1, IRON)
        m.box(side + 3, 17, 7, 1, 1, 1, IRON)
    m.box(5, 10, 5, 26, 2, 2, SHADOW)
    m.box(5, 11, 6, 26, 2, 1, GRAIN)
    if fitted:
        # A sail rests open on the two trestles. Its rib and edge tapes converge on the nose.
        # Step the panels along the spar so the silhouette reads from the road as well as above.
        for x in range(36):
            span = min(x, 35 - x)
            lead = 6 + 4 * span // 5
            depth = 2 + 4 * span // 5
            z = 11 + span // 5
            for y in range(lead - depth + 1, lead + 1):
                color = LINEN
                if y == lead or y == lead - depth + 1:
                    color = INK
                elif span in (2, 3, 8, 9):
                    color = TEAL
                elif (x + 3) % 8 == 0:
                    color = (200, 180, 138)
                m.box(x, y, z, 1, 1, 1, color)
            m.box(x, lead, z - 1, 1, 1, 1, GRAIN)
        m.box(17, 4, 14, 2, 16, 1, WOOD)
        m.box(16, 18, 14, 4, 2, 2, CORD)
        for y in (8, 12):
            m.box(16, y, 14, 4, 1, 1, CORD)
    else:
        # Two folded canvas rolls, leather straps, and spare spar stock.
        for x, y, length, color in [(4, 7, 25, TEAL), (8, 12, 24, LINEN)]:
            m.box(x, y, 10, length, 3, 3, color)
            m.box(x + 1, y - 1, 11, length - 2, 5, 1, color)
            for band in (x + 4, x + length - 6):
                m.box(band, y - 1, 11, 2, 5, 2, SHADOW)
                m.box(band, y, 13, 2, 3, 1, CORD)
    return m


def kettle():
    m = Cub(24, 24, 14)
    for x, y in ((5, 5), (12, 3), (16, 6), (16, 12), (12, 14), (6, 13), (4, 9)):
        m.cross_section(x, y, 0, 4, 4, 2, (100, 98, 80))
    for x, y in ((6, 8), (9, 7), (11, 10)):
        m.box(x, y, 1, 5, 2, 1, SHADOW)
        m.box(x + 1, y, 2, 3, 1, 1, (225, 133, 52))
    # Legs of the trivet and a rounded iron belly, above the banked embers.
    for x, y in ((6, 7), (14, 7), (10, 13)):
        m.box(x, y, 1, 2, 2, 4, IRON)
    m.cross_section(7, 7, 4, 9, 8, 1, IRON)
    m.cross_section(5, 5, 5, 13, 11, 4, IRON)
    m.cross_section(6, 6, 9, 11, 9, 1, RIM)
    m.cross_section(7, 7, 10, 9, 7, 1, IRON)
    m.cross_section(9, 8, 11, 5, 4, 1, RIM)
    m.box(10, 9, 12, 3, 2, 1, COPPER)
    for x in (5, 16):
        m.box(x, 10, 8, 2, 1, 4, COPPER)
    m.box(6, 10, 12, 11, 1, 1, COPPER)
    m.box(9, 10, 12, 6, 1, 2, SHADOW)
    m.box(3, 8, 7, 3, 3, 2, IRON)
    m.box(2, 7, 9, 3, 3, 1, RIM)
    # A slatted serving board with two enamel cups and a cedar spoon.
    for i in range(3):
        m.box(9, 17 + i * 2, 0, 14, 2, 1, WOOD if i == 1 else GRAIN)
    for x in (11, 17):
        m.box(x, 18, 1, 4, 3, 3, TEAL)
        m.box(x, 18, 3, 4, 3, 1, LINEN)
        m.box(x + 1, 19, 3, 2, 1, 1, SHADOW)
        m.box(x + 4, 19, 2, 1, 1, 1, TEAL)
    return m


def pet_bed():
    m = Cub(30, 20, 20)
    # Open front: a rope-strung, waxed canvas windbreak, bedroll and water dish.
    m.cross_section(3, 4, 0, 20, 14, 2, SHADOW)
    for y in range(5, 17):
        m.box(4, y, 2, 18, 1, 1, (180, 142, 89) if y % 3 else CORD)
    for x in (2, 22):
        m.box(x, 3, 0, 2, 2, 12, GRAIN)
        m.box(x, 13, 0, 2, 2, 17, WOOD)
        m.box(x, 13, 14, 2, 2, 2, CORD)
    for y in range(3, 16):
        z = 11 + (y - 3) // 2
        m.box(1, y, z, 24, 1, 1, TEAL if y % 5 else INK)
        m.box(1, y, z, 2, 1, 1, LINEN)
    m.box(2, 3, 12, 22, 1, 1, CORD)
    m.box(6, 6, 3, 14, 3, 2, INK)
    for x in (7, 17):
        m.box(x, 6, 5, 2, 3, 1, TEAL)
    m.cross_section(24, 14, 0, 6, 6, 2, COPPER)
    m.cross_section(25, 15, 2, 4, 4, 1, (117, 169, 168))
    return m


CLOTHS = {
    "bare": ((146, 117, 85), (192, 155, 102), (159, 129, 88)),
    "woodland": ((61, 93, 75), (108, 139, 99), (204, 183, 119)),
    "savanna": ((163, 114, 59), (213, 167, 94), (131, 83, 51)),
    "cinder": ((84, 76, 83), (150, 98, 90), (211, 146, 97)),
    "marsh": ((72, 99, 108), (116, 149, 144), (193, 177, 105)),
}


def display(cloth):
    mid, edge, stitch = CLOTHS[cloth]
    if cloth == "woodland":
        m = Cub(16, 16, 13)
        for y in (2, 12):
            for z in range(10):
                inset = min(z, 9-z)//2
                for x in (1+inset,12-inset):
                    m.box(x,y,z,3,2,1,END if z==9 else WOOD)
            m.box(2,y,7,12,2,2,GRAIN)
        for x in (3,11): m.box(x,2,7,2,12,2,WOOD)
        m.box(3,2,8,10,12,1,mid)
        for x in range(3,13):
            drop=2+(x%3==0)
            m.box(x,13,9-drop,1,1,drop,edge if x in (3,12) else mid)
        m.box(1,3,9,2,2,3,WOOD);m.box(13,11,9,2,2,3,WOOD)
        m.box(12,3,9,2,3,1,stitch);m.box(13,2,9,1,2,1,CORD)
        return m
    if cloth == "savanna":
        m=Cub(16,16,13)
        for x in (1,12):
            for y in (2,11):m.box(x,y,0,3,3,4,WOOD)
        m.box(1,2,3,14,12,2,GRAIN)
        for y in range(2,14):
            for x in range(1,15):
                m.box(x,y,5,1,1,1,mid if ((x//2)+(y//2))%2 else edge)
        for x in (3,12):m.box(x,2,5,1,12,1,SHADOW)
        m.box(13,1,3,2,2,8,WOOD);m.box(14,1,10,2,2,1,CORD)
        m.box(15,2,7,1,2,4,edge);m.box(14,3,6,1,1,2,stitch)
        return m
    if cloth == "cinder":
        m=Cub(16,16,13)
        m.cross_section(0,1,0,16,14,2,(79,73,84))
        m.cross_section(2,2,2,12,12,2,(98,89,98))
        m.cross_section(4,4,4,8,8,1,COPPER)
        for x in (1,13):
            m.box(x,5,3,2,5,2,IRON);m.box(x,5,5,2,2,4,SHADOW)
            m.box(x,6,8,2,2,2,IRON);m.box(x,7,9,2,1,1,COPPER)
        m.box(4,12,3,6,1,1,(123,111,118))
        return m
    if cloth == "marsh":
        m=Cub(16,16,14)
        for x in (2,12):
            for y in (2,12):
                m.box(x,y,0,2,2,6,WOOD);m.box(x-1,y,3,3,2,1,CORD)
        for y in (2,11): m.box(1,y,4,14,3,1,edge)
        for x in range(1,15):
            for y in range(1,15):m.box(x,y,5,1,1,1,CORD if (x+y//2)%3 else GRAIN)
        for y in (1,13):m.box(1,y,6,14,1,1,END)
        for x in (1,14):m.box(x,1,6,1,13,2,GRAIN)
        for x in range(2,14):
            rise=min(x-2,13-x,3)
            m.box(x,1,8+rise,1,2,2,CORD if x in (4,9) else GRAIN)
        for x in (2,13):m.box(x,1,6,1,2,3,GRAIN)
        return m
    m = Cub(16, 16, 13)
    for x in (2, 12):
        for y in (2, 12):
            m.box(x, y, 0, 2, 2, 10, WOOD)
    m.box(2, 3, 3, 2, 11, 1, GRAIN)
    m.box(12, 3, 3, 2, 11, 1, GRAIN)
    m.box(2, 7, 3, 12, 2, 1, SHADOW)
    for y in (1, 5, 9):
        m.box(1, y, 9, 14, 4, 2, GRAIN if y == 5 else WOOD)
    m.box(3, 1, 11, 10, 13, 1, mid)
    for x in (3, 12):
        m.box(x, 1, 11, 1, 13, 1, edge)
    m.box(3, 1, 7, 10, 1, 4, mid)
    for x in range(3, 13):
        m.box(x, 1, 7 + (x % 3 == 0), 1, 1, 1, stitch)
    return m


# Keep later additions beyond the established lexical model slots.
TRAIL_PREFIX = "z" * 32 + "-trail-"


def traveling_roll():
    m = Cub(18, 11, 12)
    # Blanket wrapped crosswise, two leather straps and a carrying loop.
    outline = ((2, 7), (1, 9), (0, 11), (0, 11), (0, 11), (1, 9), (2, 7), (3, 5))
    for x in range(18):
        strap = x in (4, 5, 12, 13)
        for z, (y, breadth) in enumerate(outline):
            color = SHADOW if strap else TEAL if z > 1 else (59, 93, 83)
            if strap and z >= 5:
                color = WOOD
            m.box(x, y, z, 1, breadth, 1, color)
    for x in (0, 17):
        m.box(x, 2, 2, 1, 7, 3, LINEN)
        m.box(x, 3, 3, 1, 5, 2, TEAL)
        m.box(x, 4, 4, 1, 3, 1, GRAIN)
    for x in (4, 12):
        m.box(x, 9, 4, 2, 1, 2, COPPER)
        m.box(x, 5, 7, 2, 2, 3, SHADOW)
    m.box(5, 5, 10, 8, 2, 1, WOOD)
    m.box(6, 5, 11, 6, 1, 1, GRAIN)
    return m


def traveling_pipe():
    m = Cub(18, 5, 6)
    m.box(1, 1, 1, 15, 3, 3, (154, 110, 57))
    m.box(2, 1, 4, 13, 2, 1, (197, 157, 86))
    for x in (4, 5, 14):
        m.box(x, 0, 2, 1, 5, 2, TEAL)
        m.box(x, 1, 4, 1, 3, 1, CORD)
    for x in (7, 9, 11, 13):
        m.box(x, 2, 4, 1, 1, 1, SHADOW)
    m.box(0, 2, 2, 3, 2, 2, (95, 69, 47))
    m.box(16, 1, 1, 2, 3, 3, GRAIN)
    m.box(17, 2, 2, 1, 1, 1, SHADOW)
    return m


def generate(output):
    output.mkdir(parents=True, exist_ok=True)
    models = {"wing-folded":rack(False), "wing-fitted":rack(True), "kettle":kettle(), "pet-bed":pet_bed()}
    traveling_roll().save(output, "roll", TRAIL_PREFIX)
    traveling_pipe().save(output, "pipe", TRAIL_PREFIX)
    for cloth in CLOTHS:
        models["keepsake-" + cloth] = display(cloth)
    for name, model in models.items():
        model.save(output, name, PREFIX)


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--out", type=Path, default=runtime_path("zz-nova-fieldcraft") / "models")
    generate(parser.parse_args().out)

