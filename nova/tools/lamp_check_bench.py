"""Carve the trestle, grounded pick, assay slate and lamp trimmer for the tower entrance."""
from asset_paths import runtime_path
from grove_models import Cub

OAK = (127, 86, 55)
GRAIN = (155, 109, 66)
END = (177, 137, 86)
HEART = (83, 61, 46)
IRON = (82, 91, 91)
STEEL = (154, 170, 163)
EDGE = (192, 197, 177)
CORD = (184, 150, 97)


def carve():
    m = Cub(48, 23, 30)
    for x in (5, 37):
        for y in (3, 16):
            for z in range(11):
                foot = x + (1 if x < 20 else -1) * (z // 5)
                m.box(foot, y, z, 3, 4, 1, END if z == 0 else OAK)
        m.box(x + (1 if x < 20 else -1), 3, 9, 4, 17, 2, GRAIN)
    m.box(7, 10, 4, 34, 3, 2, HEART)
    m.box(5, 10, 5, 3, 3, 1, END)
    m.box(39, 10, 5, 3, 3, 1, END)
    for i, y in enumerate((1, 6, 11, 16)):
        m.box(1, y, 11, 46, 5, 2, (GRAIN, OAK, GRAIN, END)[i])
        for x in (6, 40):
            m.box(x, y + 2, 12, 1, 1, 1, IRON)
    # Slate is held by a shallow oak stop. The working specimen sits on its bare face.
    m.box(5, 11, 13, 15, 8, 1, (80, 89, 92))
    m.box(4, 10, 13, 1, 10, 2, HEART)
    m.box(5, 18, 14, 3, 1, 1, (157, 159, 146))
    for x, y in ((21, 8), (24, 11), (18, 6), (17, 8)):
        m.box(x, y, 13, 1, 2, 1, (160, 151, 125))
    # The ash haft leans from the floor onto the front edge. The socket wraps
    # it, then the two tapered steel shoulders bend toward their separate tips.
    for z in range(23):
        m.box(24+z//3, z//4, z, 3, 3, 1, CORD if z in (4, 6, 8) else END)
    m.box(30, 4, 21, 4, 4, 4, IRON)
    m.box(31, 5, 25, 2, 2, 1, END)
    for x in range(21, 44):
        distance = abs(x-32)
        z = 23 - max(0, distance-3)//2
        depth = 2 if distance > 7 else 4
        m.box(x, 5, z, 1, depth, 2 if distance < 9 else 1, STEEL)
        if distance < 8:
            m.box(x, 5, z+2, 1, 1, 1, EDGE)
    # Scraped brass rim, wick-trimming shears and leather ties on the far end.
    m.box(35, 17, 13, 7, 2, 1, IRON)
    m.box(39, 16, 14, 6, 1, 1, STEEL)
    for y in (16, 19):
        m.box(33, y, 13, 4, 1, 1, CORD)
    m.box(33, 17, 13, 1, 2, 1, CORD)
    return m


if __name__ == "__main__":
    carve().save(runtime_path("zzz-nova-motion") / "models", "46-lamp-check-bench", "")
