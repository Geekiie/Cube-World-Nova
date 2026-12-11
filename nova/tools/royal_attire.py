"""Patch 731: what a grand capital's king and queen wear (the player, 2026-12-10: they "should look royal").

Two crowns worn as hats (HatFitting.h KingCrown and QueenCrown: a ring fitted to the top of the head and
hair, like the wildflower crown) and two robes on the humanoid chest canvas of quest_attire.py's robes
(12 x 10 x 14, +Y is the front). CityQuarters.inl `dress` puts them on the Monarch spawns of
GrandCitadel.inl.

Writes additions/zz-nova-fieldcraft/models/royal-*.cub; their permanent slots are rows 11600-11603 of
additions/zz-nova-fieldcraft/model-slots.tsv (appended here once).
Run:  python -B "D:\\Cube World Nova\\Wollay Reconstruction\\LivingWorld\\tools\\royal_attire.py"
"""
from pathlib import Path
import struct

LW = Path(__file__).resolve().parents[1]
OUT = LW / "additions" / "zz-nova-fieldcraft" / "models"
SLOTS = LW / "additions" / "zz-nova-fieldcraft" / "model-slots.tsv"
ROWS = [(11600, "royal-king-crown.cub"), (11601, "royal-queen-crown.cub"),
        (11602, "royal-king-robe.cub"), (11603, "royal-queen-gown.cub")]

GOLD, GOLD_D, GLINT = (232, 184, 62), (188, 138, 40), (255, 226, 120)
RUBY, SAPPHIRE, EMERALD, DIAMOND, PEARL = (206, 30, 46), (44, 92, 214), (36, 168, 92), (150, 232, 244), (246, 242, 232)
VELVET, VELVET_D = (150, 24, 40), (116, 16, 30)
CRIMSON, CRIMSON_D = (172, 30, 38), (134, 20, 30)
VIOLET, VIOLET_D = (112, 60, 168), (84, 42, 132)
ERMINE, FLECK = (244, 240, 228), (44, 40, 40)


class Model:
    def __init__(self, w, d, h):
        self.w, self.d, self.h = w, d, h
        self.v = {}

    def put(self, x, y, z, c):
        if 0 <= x < self.w and 0 <= y < self.d and 0 <= z < self.h:
            self.v[x, y, z] = c

    def box(self, x, y, z, w, d, h, c):
        for k in range(z, z + h):
            for j in range(y, y + d):
                for i in range(x, x + w):
                    self.put(i, j, k, c)

    def cross(self, x, y, z, w, d, h, c):
        """A box with its four corner columns stepped away (grove_models.Cub.cross_section)."""
        self.box(x + 1, y, z, w - 2, d, h, c)
        self.box(x, y + 1, z, w, d - 2, h, c)

    def ring(self, x0, y0, x1, y1, z0, z1, c):
        """A one-voxel wall just outside the inner box [x0,x1) x [y0,y1), its corners rounded."""
        cells = []
        for x in range(x0 - 1, x1 + 1):
            for y in range(y0 - 1, y1 + 1):
                edge = x in (x0 - 1, x1) or y in (y0 - 1, y1)
                corner = x in (x0 - 1, x1) and y in (y0 - 1, y1)
                if edge and not corner:
                    cells.append((x, y))
                elif corner:
                    cells.append((x + (1 if x == x0 - 1 else -1), y + (1 if y == y0 - 1 else -1)))
        for z in range(z0, z1):
            for x, y in cells:
                self.put(x, y, z, c)
        return cells

    def save(self, name):
        data = bytearray(self.w * self.d * self.h * 3)
        for (x, y, z), c in self.v.items():
            i = 3 * ((z * self.d + y) * self.w + x)
            data[i:i + 3] = bytes(max(8, min(255, q)) for q in c)
        OUT.mkdir(parents=True, exist_ok=True)
        (OUT / name).write_bytes(struct.pack("<3i", self.w, self.d, self.h) + data)


def king_crown():
    # Canvas 14 x 14 x 6, inner box [1,13) both ways, seat 0 (HatFit). +Y is the face.
    m = Model(14, 14, 6)
    cells = m.ring(1, 1, 13, 13, 0, 2, GOLD)
    for x, y in cells:
        m.put(x, y, 0, GOLD_D)                      # the darker foot of the band
    # Points: tall on the four axes, short between them, a pearl on every tip.
    for x, y in cells:
        on_axis = (x in (6, 7) and y in (0, 13)) or (y in (6, 7) and x in (0, 13))
        between = (x in (3, 10) and y in (0, 13)) or (y in (3, 10) and x in (0, 13))
        if on_axis:
            for z in (2, 3, 4):
                m.put(x, y, z, GOLD)
            m.put(x, y, 5, PEARL if x in (6, 7) and y == 13 else GLINT)
        elif between:
            m.put(x, y, 2, GOLD)
            m.put(x, y, 3, GLINT)
    # Jewels in the band: a ruby over the brow, sapphires at the sides, an emerald behind.
    for x in (6, 7):
        m.put(x, 13, 1, RUBY)
        m.put(x, 0, 1, EMERALD)
    for y in (6, 7):
        m.put(0, y, 1, SAPPHIRE)
        m.put(13, y, 1, SAPPHIRE)
    # The velvet cap inside the points.
    m.cross(2, 2, 2, 10, 10, 1, VELVET_D)
    m.cross(3, 3, 3, 8, 8, 1, VELVET)
    m.box(6, 6, 4, 2, 2, 1, GOLD)
    m.save("royal-king-crown.cub")


def queen_crown():
    # A lighter circlet: one course of gold, a tall front with a diamond, pearls round it.
    m = Model(14, 14, 6)
    cells = m.ring(1, 1, 13, 13, 0, 1, GOLD)
    for x, y in cells:
        if (x + y) % 3 == 0:
            m.put(x, y, 1, PEARL)
    for x in (5, 6, 7, 8):
        m.put(x, 13, 1, GOLD)
    for x in (6, 7):
        m.put(x, 13, 2, DIAMOND)
        m.put(x, 13, 3, GOLD)
    m.put(6, 13, 4, GLINT)
    m.put(7, 13, 4, GLINT)
    for y in (6, 7):
        m.put(0, y, 1, GOLD)
        m.put(13, y, 1, GOLD)
        m.put(0, y, 2, SAPPHIRE)
        m.put(13, y, 2, SAPPHIRE)
    for x in (6, 7):
        m.put(x, 0, 1, GOLD)
    m.save("royal-queen-crown.cub")


def king_robe():
    m = Model(12, 10, 14)
    m.cross(1, 1, 0, 10, 8, 4, CRIMSON)             # the skirt of the robe
    m.cross(1, 1, 0, 10, 8, 1, ERMINE)              # its ermine hem
    m.cross(2, 2, 4, 8, 6, 8, CRIMSON)              # the body
    m.cross(2, 2, 5, 8, 6, 1, GOLD)                 # belt
    m.box(5, 7, 5, 2, 1, 1, GLINT)                  # buckle
    m.box(5, 8, 0, 2, 1, 4, ERMINE)                 # the ermine fall down the front
    m.box(5, 7, 6, 2, 1, 4, ERMINE)
    m.cross(1, 1, 10, 10, 8, 2, ERMINE)             # the mantle over the shoulders
    m.cross(2, 2, 12, 8, 6, 1, ERMINE)
    m.box(4, 3, 12, 4, 4, 1, CRIMSON_D)             # the neck
    for x, y, z in ((2, 8, 10), (5, 8, 11), (8, 8, 10), (1, 5, 11), (10, 4, 10), (3, 1, 11), (7, 1, 10), (9, 8, 11),
                    (5, 8, 2), (6, 8, 0), (6, 7, 8), (2, 1, 0), (9, 1, 0), (1, 4, 0), (10, 6, 0)):
        m.put(x, y, z, FLECK)                       # ermine tails
    for x in (3, 8):
        m.box(x, 7, 6, 1, 1, 4, GOLD_D)             # gold edging beside the fall
    m.box(4, 8, 9, 4, 1, 1, GOLD)                   # the chain of office
    m.put(5, 8, 8, RUBY)
    m.put(6, 8, 8, RUBY)
    for x, y in ((1, 3), (1, 6), (10, 3), (10, 6), (4, 1), (7, 1)):
        m.put(x, y, 2, CRIMSON_D)                   # folds
    m.save("royal-king-robe.cub")


def queen_gown():
    m = Model(12, 10, 14)
    m.cross(0, 0, 0, 12, 10, 2, VIOLET)             # a wide gown
    m.cross(0, 0, 0, 12, 10, 1, GOLD)               # gold hem
    m.cross(1, 1, 2, 10, 8, 2, VIOLET)
    m.cross(3, 2, 4, 6, 6, 8, VIOLET)               # the bodice
    m.cross(3, 2, 5, 6, 6, 1, GOLD)                 # girdle
    m.box(5, 7, 4, 2, 1, 1, GLINT)
    m.box(5, 9, 0, 2, 1, 2, PEARL)                  # the pale panel down the front
    m.box(5, 8, 2, 2, 1, 2, PEARL)
    m.box(5, 7, 6, 2, 1, 4, PEARL)
    for z in (1, 3, 7, 9):
        m.put(5, 9 if z < 2 else 8 if z < 4 else 7, z, GOLD)
    m.cross(2, 1, 10, 8, 8, 2, ERMINE)              # a short ermine cape
    for x, y, z in ((3, 8, 10), (8, 8, 11), (2, 4, 11), (9, 5, 10), (5, 1, 10)):
        m.put(x, y, z, FLECK)
    m.box(4, 3, 12, 4, 4, 1, VIOLET_D)
    m.box(4, 8, 10, 4, 1, 1, GOLD)                  # necklace
    m.put(5, 8, 9, SAPPHIRE)
    m.put(6, 8, 9, SAPPHIRE)
    for x, y in ((0, 3), (0, 6), (11, 3), (11, 6), (3, 0), (8, 0)):
        m.put(x, y, 1, VIOLET_D)
    m.save("royal-queen-gown.cub")


def add_slots():
    text = SLOTS.read_text(encoding="utf-8")
    add = [f"{n}\tzz-nova-fieldcraft/{name}" for n, name in ROWS if f"zz-nova-fieldcraft/{name}" not in text]
    if add:
        if not text.endswith("\n"):
            text += "\n"
        SLOTS.write_text(text + "\n".join(add) + "\n", encoding="utf-8", newline="\n")
    return len(add)


if __name__ == "__main__":
    king_crown(); queen_crown(); king_robe(); queen_gown()
    print("models written;", add_slots(), "slot rows added")
