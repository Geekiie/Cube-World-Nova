"""Carve the Red Axle wreck and its split freight case in the native RGB CUB format."""

from asset_paths import runtime_path
from grove_models import Cub


TIMBER = (137, 93, 56)
SPLIT = (198, 150, 94)
HEART = (164, 115, 69)
SHADE = (84, 59, 41)
IRON = (66, 68, 71)
RIM = (89, 91, 96)
PIN = (149, 141, 118)
RED = (149, 66, 49)
DARK_RED = (107, 52, 42)


def wheel(model, cx, cy, cz, fallen=False):
    # The detached wheel lies at a shallow angle to the dirt. The rim has torn
    # away over two spokes where the square tenon broke out of the hub.
    for a in range(-7, 8):
        for b in range(-7, 8):
            radius = a*a+b*b
            if radius > 56 or (fallen and a < -1 and b > 2 and radius > 31):
                continue
            if radius >= 41:
                color = RIM if b >= 3 else IRON
            elif radius >= 31:
                color = TIMBER
            elif abs(a) <= 1 or abs(b) <= 1 or abs(abs(a)-abs(b)) == 0:
                color = HEART if b >= 0 else TIMBER
            else:
                continue
            if fallen:
                model.box(cx+a, cy+b, cz+(b+7)//6, 1, 1, 2, color)
            else:
                model.box(cx+a, cy, cz+b, 1, 2, 1, color)
    if fallen:
        model.box(cx-2, cy-2, cz+2, 5, 5, 2, SHADE)
        model.box(cx-1, cy-1, cz+4, 3, 3, 1, SPLIT)
    else:
        model.box(cx-2, cy-1, cz-2, 5, 4, 5, SHADE)
        model.box(cx-1, cy-2, cz-1, 3, 6, 3, PIN)


def wagon():
    m = Cub(59, 29, 27)
    # Rear axle carries two wheels. The front pin on the road side splintered.
    for x in (17, 45):
        m.box(x-1, 5 if x == 45 else 9, 6, 3, 19 if x == 45 else 15, 3, SHADE)
        wheel(m, x, 23, 7)
    wheel(m, 45, 4, 7)
    m.box(16, 7, 6, 2, 4, 2, SPLIT)
    # Deck and undercarriage settle toward the missing wheel. Individual
    # split ends, grain at the breaks, dark iron nails and red ties face out.
    for y in range(7, 23):
        for x in range(9+y%3, 54-y%2):
            rise = 9 + min(3, (x-9)//13 + (y-7)//8)
            color = (TIMBER, HEART, TIMBER, SPLIT, HEART)[((y-7)//3)%5]
            m.box(x, y, rise, 1, 1, 2, SHADE if (y-7)%4 == 3 else color)
    for x in range(11, 53):
        low = 7+(x-11)//17
        for y in (9, 19):
            m.box(x, y, low, 1, 3, 4, SHADE)
        for y in (6, 22):
            h = 10+(x-11)//15+(y-6)//13
            m.box(x, y, h+1, 1, 2, 3, TIMBER)
            if x > 24 or y == 22:
                m.box(x, y, h+5, 1, 2, 2, HEART)
    for x in (14, 30, 49):
        for y in (6, 22):
            base = 10+(x-11)//15+(y-6)//13
            m.box(x, y-1, base, 3, 3, 9 if x != 14 else 7, TIMBER)
            m.box(x+1, y-1 if y == 6 else y+1, base+3, 1, 1, 1, PIN)
    for x in range(4, 22):
        z = 2+(x-4)//3
        m.box(x, 11, z, 1, 2, 2, SPLIT if x < 9 else HEART)
    m.box(49, 6, 16, 3, 2, 2, DARK_RED)
    for z in range(3, 17):
        m.box(50-(16-z)//6, 5, z, 1, 1, 1, RED)
    return m


def spill():
    m = Cub(37, 24, 14)
    wheel(m, 10, 10, 0, fallen=True)
    # A matching corner of the actual stamped case: iron straps, ochre canvas,
    # red bindings. Through the torn end one can see the straw and broken slats.
    m.box(19, 8, 0, 14, 10, 2, SHADE)
    for z in range(2, 9):
        c = HEART if z//2%2 else TIMBER
        m.box(31, 8, z, 2, 10, 1, c)
        m.box(19+(z//3), 16, z, 14-(z//3), 2, 1, c)
        m.box(23+(z%3), 8, z, 10-(z%3), 2, 1, c)
        m.box(19, 13, z, 2, 4 if z < 6 else 2, 1, SPLIT)
        if z in (3, 7):
            m.box(25, 8, z, 8, 1, 1, IRON)
    m.box(21, 10, 2, 9, 6, 2, (160, 127, 75))
    for i in range(3):
        m.box(24+i*2, 11, 4+i%2, 2, 4, 3, (193, 147, 86))
    m.box(26, 10, 7, 2, 5, 1, DARK_RED)
    m.box(27, 8, 5, 2, 4, 2, RED)
    for i in range(8):
        m.box(27+i//3, 8-i, max(0, 5-i), 2, 1, 1, RED if i < 4 else DARK_RED)
    for x, y, length in ((16, 5, 5), (18, 18, 4), (31, 4, 2)):
        m.box(x, y, 0, length, 1, 1, SPLIT)
    return m


if __name__ == "__main__":
    output = runtime_path("zzz-nova-motion") / "models"
    wagon().save(output, "54-brams-broken-axle", prefix="")
    spill().save(output, "55-brams-spilled-freight", prefix="")
