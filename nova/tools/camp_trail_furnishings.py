"""Shape the four weathered fittings that returning campers carry with their tent."""
from asset_paths import runtime_path
from grove_models import Cub

ASH = (146, 105, 61)
HEARTWOOD = (94, 70, 48)
BINDING = (186, 151, 98)
FLAX = (213, 188, 137)
LEATHER = (119, 75, 49)
COPPER = (168, 112, 66)
PEWTER = (137, 145, 141)


def snowshoes():
    # Two narrow, bowed ash frames with rawhide webbing and open heel loops.
    m = Cub(15, 6, 19)
    for offset, depth in ((0, 1), (6, 3)):
        for z in range(18):
            x = offset + z // 7
            left, right = ((2, 3) if z in (0, 16, 17) else
                           (1, 4) if z in (1, 2, 14, 15) else (0, 5))
            m.box(x + left, depth, z, 1, 2, 1, ASH)
            m.box(x + right, depth, z, 1, 2, 1, HEARTWOOD)
            if z in (4, 8, 12, 15):
                m.box(x + left, depth, z, right - left + 1, 1, 1, BINDING)
            elif 4 < z < 13:
                m.box(x + 1 + (z % 4), depth, z, 1, 1, 1, FLAX)
        m.box(offset + 2, depth - 1, 7, 2, 2, 1, LEATHER)
        m.box(offset + 2, depth - 1, 8, 1, 1, 2, LEATHER)
    return m


def waterskin():
    # A filled goat-hide bottle and a rolled striped shade cloth on its forked peg.
    m = Cub(13, 7, 16)
    m.box(9, 3, 0, 2, 2, 15, ASH)
    m.box(7, 3, 11, 5, 2, 2, HEARTWOOD)
    for z, x, width, depth in ((1, 2, 5, 3), (2, 1, 7, 4), (3, 0, 8, 5),
                               (4, 0, 8, 5), (5, 1, 7, 5), (6, 2, 6, 4),
                               (7, 3, 4, 3), (8, 4, 2, 3)):
        m.box(x, 1, z, width, depth, 1, LEATHER)
        m.box(x, 1, z, 1, 1, 1, COPPER)
    m.box(4, 2, 9, 2, 2, 1, BINDING)
    m.box(5, 3, 8, 1, 1, 3, HEARTWOOD)
    m.box(5, 3, 10, 5, 1, 1, HEARTWOOD)
    for x in range(2, 13):
        color = (113, 144, 143) if x in (5, 6, 10) else FLAX
        m.box(x, 2, 12, 1, 4, 2, color)
        m.box(x, 3, 14, 1, 2, 1, color)
    return m


def spare_lead():
    # Three hanging loops of plaited cord, hung by the clasp above a brush.
    m = Cub(11, 6, 13)
    m.box(7, 3, 0, 2, 2, 13, ASH)
    m.box(2, 2, 10, 7, 2, 2, HEARTWOOD)
    for x, y, width, bottom in ((1, 1, 6, 2), (3, 2, 5, 3), (4, 3, 5, 5)):
        m.box(x, y, bottom + 1, 1, 1, 9 - bottom, BINDING)
        m.box(x + width, y, bottom + 1, 1, 1, 9 - bottom, LEATHER)
        m.box(x + 1, y, bottom, width - 1, 1, 1, ASH)
        m.box(x + 1, y, 10, width - 1, 1, 1, BINDING)
    m.box(1, 1, 8, 2, 2, 1, PEWTER)
    m.box(0, 3, 0, 4, 3, 1, HEARTWOOD)
    m.box(0, 3, 1, 4, 2, 1, FLAX)
    return m


def pennant():
    # A guide's split-tail course flag with a cross-stitch and two furling ties.
    m = Cub(13, 5, 20)
    m.box(1, 2, 0, 2, 2, 19, HEARTWOOD)
    m.box(1, 2, 17, 2, 2, 3, COPPER)
    for x in range(3, 13):
        y = 2 if x < 7 or x > 10 else 1
        bottom = 9 + max(0, x - 7) // 2
        top = 16 - (x - 3) // 4
        for z in range(bottom, top + 1):
            cut = x > 8 and abs(z - (bottom + top) // 2) < (x - 7) // 2
            if not cut:
                color = FLAX if (x, z) in {(5, 12), (6, 13), (6, 14), (7, 14), (8, 13)} else (91, 124, 124)
                m.box(x, y, z, 1, 1, 1, color)
    for z in (10, 16):
        m.box(0, 1, z, 4, 3, 1, BINDING)
    return m


if __name__ == "__main__":
    folder = runtime_path("zz-nova-fieldcraft") / "models"
    for name, maker in (("snowshoes", snowshoes), ("waterskin", waterskin),
                        ("lead", spare_lead), ("pennant", pennant)):
        maker().save(folder, "-camp-" + name, prefix="z" * 98)
