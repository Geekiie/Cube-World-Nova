"""Rebuild the original CUB parts for the Rune Grove. No game files required."""

import argparse
import math
from pathlib import Path
from asset_paths import runtime_path
import struct


MODELS = runtime_path("wollay-quests") / "models"
EMPTY = (0, 0, 0)


class Cub:
    def __init__(self, w, d, h):
        self.w, self.d, self.h = w, d, h
        self.pixels = bytearray(w * d * h * 3)

    def box(self, x, y, z, w, d, h, color):
        assert 0 <= x <= x + w <= self.w
        assert 0 <= y <= y + d <= self.d
        assert 0 <= z <= z + h <= self.h
        row = bytes(color) * w
        for iz in range(z, z + h):
            for iy in range(y, y + d):
                start = 3 * (x + self.w * (iy + self.d * iz))
                self.pixels[start:start + len(row)] = row

    def cross_section(self, x, y, z, w, d, h, color):
        """Step away the corners of a log, crown or piece of cut masonry."""
        self.box(x + 1, y, z, w - 2, d, h, color)
        self.box(x, y + 1, z, w, d - 2, h, color)

    def save(self, directory, name, prefix="zz-grove-"):
        data = struct.pack("<iii", self.w, self.d, self.h) + self.pixels
        (directory / (prefix + name + ".cub")).write_bytes(data)


# Bark grain follows each log's long axis. Use the bright heartwood sparingly
# at broken ends, as seen on the outside of the hands in B04/02.
BARK = (113, 73, 42)
LIGHT_BARK = (134, 87, 46)
DARK_BARK = (86, 54, 36)
WOOD = (163, 113, 55)
RING = (188, 143, 72)
HOLLOW = (47, 34, 26)
EYE = (57, 176, 157)
LEAF_SHADOW = (82, 124, 36)
LEAF = (112, 158, 39)
LEAF_TIP = (147, 188, 42)


def trunk():
    m = Cub(18, 14, 20)
    m.cross_section(5, 4, 1, 9, 8, 4, DARK_BARK)
    m.cross_section(3, 3, 4, 13, 9, 5, BARK)
    m.cross_section(2, 2, 9, 15, 11, 6, BARK)
    m.cross_section(1, 2, 15, 16, 11, 3, LIGHT_BARK)
    m.cross_section(3, 3, 18, 12, 8, 2, DARK_BARK)
    # Alpha's Animation matrices face local +Y. The eye slit belongs to
    # the living trunk; the small separately posed rider sits above it.
    m.box(3, 12, 12, 13, 2, 3, HOLLOW)
    for x in (5, 11):
        m.box(x, 13, 12, 2, 1, 3, EYE)
    m.box(4, 12, 15, 11, 2, 1, LIGHT_BARK)
    m.box(6, 11, 7, 6, 2, 2, HOLLOW)
    m.box(7, 11, 6, 4, 1, 1, DARK_BARK)
    m.box(1, 7, 11, 2, 2, 5, LIGHT_BARK)
    m.box(15, 6, 8, 2, 2, 4, DARK_BARK)
    m.box(13, 2, 5, 2, 3, 8, LIGHT_BARK)
    m.box(5, 2, 6, 2, 2, 8, DARK_BARK)
    # Short raised bark seams catch raking light on the rear and flanks.
    # The cambium knot is off-center, leaving the trunk readable at a distance.
    for x, y, z, height in ((3, 2, 8, 6), (4, 1, 12, 5), (5, 1, 14, 4),
                             (12, 2, 4, 4), (13, 1, 7, 6), (14, 1, 11, 4)):
        m.box(x, y, z, 2, 2, height, LIGHT_BARK)
    m.cross_section(8, 0, 9, 5, 4, 5, DARK_BARK)
    m.box(9, 0, 10, 3, 1, 3, WOOD)
    m.box(10, 0, 11, 1, 1, 1, DARK_BARK)
    m.box(1, 4, 7, 2, 4, 5, DARK_BARK)
    m.box(1, 6, 11, 2, 3, 5, LIGHT_BARK)
    m.box(15, 3, 9, 2, 4, 4, LIGHT_BARK)
    return m


def leaf_cluster(m, x, y, z, w, d, h):
    m.cross_section(x + 1, y + 1, z, w - 2, d - 2, 1, LEAF_SHADOW)
    m.cross_section(x, y, z + 1, w, d, h - 2, LEAF)
    m.cross_section(x + 1, y + 1, z + h - 1, w - 2, d - 2, 1, LEAF_TIP)


def canopy_with_rider():
    # Fork the pollarded limbs around the rider. Nothing bridges the two
    # crowns at eye level. The forward seat clears the trunk's face socket.
    m = Cub(30, 18, 24)
    m.cross_section(8, 3, 2, 13, 8, 3, DARK_BARK)
    m.cross_section(8, 4, 5, 14, 8, 3, BARK)
    for x, direction, rise in ((9, -1, 1), (18, 1, 0)):
        for j in range(6):
            y = 4 + j // 3
            z = 5 + 2*j + rise
            xx = x + direction*j
            m.cross_section(xx, y, z, 5, 6, 4, BARK)
            m.box(xx + (1 if direction < 0 else 3), y, z+1, 1, 2, 3, LIGHT_BARK)
    # Secondary branch forks can be seen beneath the canopy in profile.
    m.cross_section(3, 2, 14, 4, 7, 5, DARK_BARK)
    m.cross_section(4, 1, 17, 4, 5, 4, BARK)
    m.cross_section(21, 9, 13, 4, 6, 5, DARK_BARK)
    m.cross_section(23, 10, 16, 4, 6, 4, BARK)
    leaf_cluster(m, 0, 5, 18, 12, 11, 4)
    leaf_cluster(m, 3, 0, 20, 10, 10, 4)
    leaf_cluster(m, 19, 2, 17, 11, 11, 5)
    leaf_cluster(m, 21, 8, 18, 9, 10, 4)
    leaf_cluster(m, 17, 1, 20, 9, 8, 3)
    # The dorsal branch forms a saddle. Boots hang over a visible split
    # below the rider's coat; the beard, gloves and hat do not share a plane.
    m.cross_section(10, 6, 7, 10, 8, 3, BARK)
    m.cross_section(11, 8, 9, 8, 6, 2, WOOD)
    m.box(12, 9, 10, 6, 4, 4, (90, 111, 64))
    for x in (11, 17):
        m.box(x, 11, 9, 2, 4, 2, (110, 88, 58))
        m.box(x, 13, 7, 2, 3, 2, (75, 60, 44))
    m.cross_section(11, 9, 14, 8, 6, 5, (219, 171, 112))
    m.box(11, 10, 15, 1, 3, 3, (177, 122, 66))
    m.box(11, 9, 14, 8, 2, 4, (171, 131, 82))
    for x in (12, 16):
        m.box(x, 14, 16, 2, 1, 2, (73, 64, 46))
        m.box(x, 14, 16, 1, 1, 1, (66, 92, 75))
    m.box(14, 14, 15, 2, 2, 2, (228, 180, 128))
    m.box(12, 14, 13, 6, 1, 2, (211, 160, 77))
    m.box(14, 15, 12, 2, 1, 2, (229, 189, 95))
    m.cross_section(10, 8, 19, 10, 8, 1, (83, 115, 67))
    m.cross_section(12, 8, 20, 7, 6, 2, (101, 132, 74))
    for x in (10, 18):
        m.box(x, 12, 10, 2, 3, 3, (215, 168, 111))
    from archival_riders import bridle
    return bridle(m)


def bough():
    m = Cub(9, 10, 9)
    m.cross_section(1, 2, 2, 7, 6, 5, DARK_BARK)
    m.cross_section(0, 3, 4, 7, 6, 4, BARK)
    m.box(1, 5, 7, 4, 3, 2, LIGHT_BARK)
    m.box(5, 1, 1, 3, 5, 4, BARK)
    m.box(2, 8, 4, 3, 2, 2, WOOD)
    return m


def knot():
    m = Cub(10, 14, 10)
    m.cross_section(1, 3, 2, 8, 8, 6, BARK)
    # Three cut knuckles in a staggered fan wrapped around a deep palm.
    for x, y, z in ((0, 6, 2), (3, 7, 0), (6, 6, 1)):
        m.cross_section(x, y, z, 4, 6, 5, LIGHT_BARK)
        m.box(x + 1, y + 5, z + 1, 2, 1, 3, WOOD)
        m.box(x + 1, y + 5, z + 2, 1, 1, 1, RING)
    m.cross_section(1, 1, 5, 5, 6, 4, DARK_BARK)
    m.box(0, 2, 6, 2, 3, 2, LIGHT_BARK)
    return m


def walking_root():
    m = Cub(7, 10, 8)
    m.cross_section(2, 2, 2, 4, 6, 5, BARK)
    m.box(2, 4, 6, 3, 3, 2, DARK_BARK)
    for x, start, length in ((0, 4, 5), (3, 5, 5), (5, 3, 5)):
        m.box(x, start, 0, 2, length, 2, DARK_BARK)
        m.box(x, start, 2, 2, length - 2, 1, LIGHT_BARK)
    return m


def druid_cap():
    # Same centered socket grid as Alpha dwarf head/hair. Leave eyes and nose
    # uncovered at z=7..10; only the beard, temples and crown use this sprite.
    m = Cub(18, 16, 22)
    felt = (66, 95, 144)
    shade = (49, 72, 118)
    brim = (130, 150, 176)
    m.cross_section(1, 1, 12, 16, 13, 1, brim)
    m.cross_section(2, 1, 13, 14, 12, 2, shade)
    m.cross_section(3, 2, 15, 12, 10, 2, felt)
    m.cross_section(3, 2, 17, 9, 8, 2, felt)
    m.cross_section(2, 1, 19, 6, 6, 2, shade)
    m.box(1, 1, 19, 3, 3, 2, felt)
    m.box(7, 13, 12, 4, 2, 2, (165, 185, 178))
    m.box(8, 14, 13, 2, 1, 1, (65, 162, 119))
    for x in (2, 14):
        m.box(x, 5, 8, 2, 5, 4, (175, 191, 184))
    for x, y, z, depth in ((4,9,3,3), (6,11,2,3), (8,12,1,3), (10,11,2,3), (12,9,3,3)):
        m.box(x, y, z, 2, depth, 4, (192, 205, 192))
        m.box(x, y + depth - 1, z, 1, 1, 3, (159, 185, 167))
    return m


def druid_robe():
    m = Cub(10, 8, 12)
    linen = (203, 212, 190)
    fold = (163, 186, 166)
    m.cross_section(0, 1, 0, 10, 7, 4, linen)
    m.cross_section(1, 1, 4, 8, 6, 6, linen)
    m.cross_section(1, 1, 10, 8, 6, 2, fold)
    m.box(1, 2, 4, 8, 5, 1, (107, 141, 107))
    m.box(3, 6, 4, 2, 2, 2, (159, 152, 88))
    m.box(2, 7, 0, 1, 1, 3, fold)
    m.box(7, 7, 0, 1, 1, 2, fold)
    return m


# Each 3x3 inscription has distinct strokes on front and back. The joints
# around the individual keystones stay visibly dark in both phases.
GLYPHS = ("110001000", "001101111", "101000110", "110100010",
          "011010110", "100101111", "010010111", "111001011",
          "101010101", "100110010", "011000100", "011010111",
          "111101111", "111010101", "101101111", "111100110")
KEYSTONES = ((18, 38), (24, 40), (30, 40), (36, 38), (41, 34),
             (44, 28), (44, 22), (43, 16), (40, 11), (35, 7),
             (29, 6), (23, 7), (17, 10), (13, 15), (11, 21), (11, 27))
# Complete the left shoulder of the ring with two more asymmetric stones.
KEYSTONES += ((12, 32), (15, 36))
GLYPHS += ("010110001", "100011100")


def portal(active):
    m = Cub(57, 9, 48)
    stone = (74, 82, 84)
    fluting = (58, 66, 69)
    lip = (90, 96, 96)
    for x in (1, 49):
        m.box(x, 1, 0, 7, 7, 3, lip)
        m.box(x + 1, 1, 3, 5, 6, 39, stone)
        m.box(x + 2, 0, 5, 2, 8, 34, fluting)
        m.box(x, 1, 41, 7, 7, 3, lip)
        for course in (10, 19, 28, 37):
            for face in (0, 7):
                m.box(x + 2, face, course, 2, 1, 1, stone)
            m.box(x + 4, 1, course + 1, 2, 1, 1, fluting)
    m.box(1, 2, 43, 55, 5, 4, stone)
    m.box(0, 1, 46, 57, 7, 2, fluting)
    m.box(7, 2, 0, 43, 5, 2, lip)
    for z in range(2, 44):
        for x in range(7, 50):
            r = ((x - 27.5) / 17.0) ** 2 + ((z - 23.0) / 17.2) ** 2
            if r < 1.10:
                # The sealed gate in B04/04 is dark stone even in its center.
                # The open gate changes to a deep, shaded field of blue.
                c = (48, 54, 58)
                if active:
                    band = min(3, int(r * 3.8))
                    c = (28 - 2 * band, 132 - 6 * band, 192 - 7 * band)
                m.box(x, 4, z, 1, 2, 1, c)
    # Seven low tread stones span the walkable threshold. Their blue insets
    # continue the contracting circular field down to both faces at boot height.
    for n in range(7):
        left=11+n*5
        m.box(left,1,1,4,7,1,lip)
        m.box(left+1,1,2,2,7,1,(53,179,186) if active else fluting)
    for (x, z), glyph in zip(KEYSTONES, GLYPHS):
        m.box(x - 2, 2, z - 2, 5, 5, 5, stone)
        for face in (1, 7):
            m.box(x - 2, face, z - 2, 5, 1, 5, fluting)
            for pos, bit in enumerate(glyph):
                if bit == "1":
                    color = (48, 214, 182) if active else (27, 30, 34)
                    m.box(x - 1 + pos % 3, face, z + 1 - pos // 3, 1, 1, 1, color)
    return m


def rune_stone():
    # B04/03 shows an inscribed tablet set among narrower and taller basalt
    # ribs. Each side carries the same recessed, split cyan character.
    m = Cub(10, 7, 15)
    basalt = (56, 76, 83)
    facet = (67, 91, 96)
    shade = (42, 59, 67)
    m.cross_section(0, 0, 0, 10, 7, 3, shade)
    m.cross_section(1, 0, 2, 8, 7, 10, basalt)
    m.cross_section(1, 1, 11, 7, 5, 3, basalt)
    m.box(2, 2, 14, 4, 3, 1, facet)
    for x, y, h in ((0, 2, 8), (1, 1, 10), (1, 4, 11), (8, 2, 8), (8, 4, 6)):
        m.box(x, y, 1, 2, 2, h, shade)
        m.box(x, y, h + 1, 2, 2, 1, facet)
    for face in (0, 6):
        m.box(3, face, 3, 4, 1, 9, basalt)
        for row, shape in enumerate(("100", "101", "100", "110", "101")):
            for col, bit in enumerate(shape):
                if bit == "1":
                    m.box(3 + col, face, 10 - row, 1, 1, 1,
                          (56, 185, 208) if col else (43, 157, 181))
    return m


def spiral_thorn():
    # B03/02 shows a rose-colored, upright coil above a thin, crooked trunk.
    # The coil stays open in profile. Root flare and short spurs give it depth.
    model = Cub(27, 15, 34)
    heart = (139, 68, 75)
    shade = (100, 51, 59)
    ridge = (172, 88, 90)
    tip = (199, 122, 112)

    def limb(points, radii, wood):
        for start, end, r0, r1 in zip(points, points[1:], radii, radii[1:]):
            count = max(1, math.ceil(math.dist(start, end) * 2))
            for i in range(count + 1):
                f = i / count
                cx, cy, cz = (v + (w - v) * f for v, w in zip(start, end))
                radius = r0 + (r1 - r0) * f
                for z in range(max(0, math.floor(cz-radius)), min(model.h, math.ceil(cz+radius)+1)):
                    for y in range(max(0, math.floor(cy-radius)), min(model.d, math.ceil(cy+radius)+1)):
                        for x in range(max(0, math.floor(cx-radius)), min(model.w, math.ceil(cx+radius)+1)):
                            if (x-cx)**2 + (y-cy)**2 + (z-cz)**2 <= radius**2 + .16:
                                light = wood
                                if wood == heart and (x+z//4) % 8 == 2 and y >= cy:
                                    light = ridge
                                elif wood == heart and z < cz and x <= cx:
                                    light = shade
                                model.box(x, y, z, 1, 1, 1, light)

    base = (13, 7, 2)
    for toe, elbow in [((5, 6, 0), (9, 6, 1)), ((18, 1, 0), (16, 4, 1)),
                       ((18, 12, 0), (15, 10, 1)), ((9, 13, 0), (11, 10, 1))]:
        limb([base, elbow, toe], [2.25, 1.4, .65], shade)
    limb([base, (14, 7, 6), (14, 7, 9), (12, 7, 11)], [2.35, 1.9, 1.8, 2.1], heart)
    coil, widths = [], []
    for j in range(81):
        f = j / 80
        angle = -math.pi/2 - f * 2 * math.pi * 1.18
        radius = 10.6 - f * 9
        coil.append((12 + radius * math.cos(angle), 7 + 1.3 * math.sin(angle * 1.6),
                     21.6 + radius * math.sin(angle)))
        widths.append(2.35 - f * 1.32)
    limb(coil, widths, heart)
    for j, dx, dy, dz in [(10, -2, 2, -2), (20, -3, -1, 1), (32, -1, 2, 3),
                           (43, 2, -1, 2), (54, 2, 1, -1), (66, -1, -2, -1)]:
        x, y, z = coil[j]
        limb([(x, y, z), (x+dx*.6, y+dy*.6, z+dz*.6), (x+dx, y+dy, z+dz)],
             [1.4, 1.1, .7], tip)
    # Carved chevrons are visible on either face when a traveler examines the bark.
    for y in (5, 9):
        for x, z in ((13, 5), (14, 6), (13, 7)):
            model.box(x, y, z, 1, 1, 1, (74, 169, 150))
    return model


def build(directory):
    directory.mkdir(parents=True, exist_ok=True)
    models = {"crown": canopy_with_rider(), "trunk": trunk(), "bough": bough(),
              "knot": knot(), "root": walking_root(), "cap": druid_cap(),
              "robe": druid_robe(), "sealed": portal(False), "awake": portal(True)}
    spiral_thorn().save(directory, "thorn", prefix="")
    rune_stone().save(directory, "runestone", prefix="")
    for name, model in models.items():
        model.save(directory, name)


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--out", type=Path, default=MODELS)
    build(parser.parse_args().out)
