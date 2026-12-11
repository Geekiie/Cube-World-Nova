"""Make the folded canvas and lintel disguises at the scale of an Alpha prop."""
from asset_paths import runtime_path
from grove_models import Cub

HEMP = (163, 142, 99)
FLAX = (193, 174, 129)
HEM = (121, 106, 78)
OAK = (111, 83, 58)
DARK = (61, 57, 56)
EYE = (148, 185, 157)


def wayside_canvas():
    m = Cub(31, 28, 20)
    for y in (4, 23):
        m.box(15, y, 1, 2, 2, 17, OAK)
    m.box(15, 2, 17, 2, 25, 2, OAK)
    for i in range(13):
        z = 2+round(15*i/12)
        for x in (3+i, 27-i):
            for y in range(3, 25):
                sag = int(7 <= y < 20 and 2 < i < 11)
                tint = HEM if y in (3, 24, 12) else HEMP if (y//5+i//4)%3 else FLAX
                m.box(x, y, z-sag, 2, 1, 2, tint)
    # Two turned-back flaps frame the empty, dark bedroll. A few pale stitches
    # draw the corners of an apparent smile without spelling out the creature.
    for z in range(2, 16):
        inset = (z-2)*3//5
        m.box(5+inset, 3, z, 2, 2, 1, HEMP)
        m.box(24-inset, 3, z, 2, 2, 1, FLAX)
    m.cross_section(8, 8, 1, 13, 13, 2, (93, 104, 89))
    m.box(9, 17, 3, 11, 4, 2, (127, 132, 109))
    for x in (10, 19):
        m.box(x, 11, 5, 2, 1, 1, EYE)
    for x in (1, 28):
        for y in (2, 24):
            m.box(x, y, 0, 2, 2, 4, OAK)
    return m


def pilgrim_lintel():
    m = Cub(29, 13, 30)
    stone = ((107, 110, 101),(120, 123, 111),(134, 133, 119))
    for side, x in enumerate((2, 21)):
        m.cross_section(x-1, 1, 0, 8, 11, 3, stone[0])
        for j in range(5):
            y = 3+(j+side)%2
            m.box(x, y, 3+j*4, 6, 7, 4, stone[(j+side)%3])
            m.box(x+int(side==0), y-1, 3+j*4, 5, 1, 1, stone[0])
        m.cross_section(x-1, 1, 23, 8, 11, 3, stone[2])
    m.cross_section(1, 1, 26, 27, 10, 3, stone[0])
    for x in range(4, 25, 4):
        m.box(x, 2, 28, 3, 7, 2, stone[(x//4)%3])
    m.box(11, 1, 24, 7, 5, 3, stone[2])
    # A traveler's double-chevron is interrupted at the cracked keystone.
    for x,z in ((12,25),(13,24),(15,24),(16,25)):
        m.box(x, 0, z, 1, 2, 1, (159, 145, 112))
    for x in (7, 20):
        m.box(x, 3, 21, 2, 1, 1, DARK)
        m.box(x, 2, 21, 1, 1, 1, EYE)
    return m


if __name__ == "__main__":
    directory = runtime_path("zz-nova-fieldcraft") / "models"
    for name, make in (("maw-canvas", wayside_canvas), ("maw-lintel", pilgrim_lintel)):
        make().save(directory, name, "zzzzzzzzzzzzzzzzzzzzz-")
