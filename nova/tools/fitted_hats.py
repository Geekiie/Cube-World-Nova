"""Rebuild Nova's five hats so they are worn over the head, not perched on it.

Each hat is drawn by Animation.cpp (HatFitting.h) in the head model's own voxel
space. The engine measures the head and hair it is drawn on, then maps the
hat's *fit box* (below) onto them:

  crown hats  the inner box of the crown is stretched over the head and hair
              above the brow line, so the hair is enclosed by the crown and
              the brim rests on the forehead;
  bands       the inner ring is fitted to the head's cross-section at the band
              height;
  spectacles  the lens plane rests on the face at the race's eye line.

The constants in FIT must match `HatFit` in include/cube/HatFitting.h.
Colours are Alpha's flat material tones, one step lighter per two layers.
"""
from pathlib import Path
import struct

OUT = Path(__file__).resolve().parents[1] / "overrides" / "wollay-items" / "models"

# name: (canvas w,d,h, inner x0,x1, y0,y1, seat z, interior top z)
FIT = {
    "trail-hat":        (18, 18, 7, 3, 15, 3, 15, 0, 6),
    "river-bandanna":   (14, 18, 4, 1, 13, 5, 17, 0, 3),
    "brass-spectacles": (14, 6, 4, 0, 14, 0, 6, 0, 4),
    "wildflower-crown": (14, 14, 4, 1, 13, 1, 13, 0, 2),
    "festival-antlers": (24, 14, 12, 6, 18, 1, 13, 0, 1),
}


class Model:
    def __init__(self, w, d, h):
        self.w, self.d, self.h = w, d, h
        self.v = {}

    def put(self, x, y, z, c):
        if 0 <= x < self.w and 0 <= y < self.d and 0 <= z < self.h:
            self.v[x, y, z] = c

    def box(self, x0, y0, z0, x1, y1, z1, c):
        for z in range(z0, z1):
            for y in range(y0, y1):
                for x in range(x0, x1):
                    self.put(x, y, z, c)

    def ring(self, x0, y0, x1, y1, z0, z1, c, round_corners=True):
        """A one-voxel wall just outside the inner box [x0,x1) x [y0,y1)."""
        for z in range(z0, z1):
            for x in range(x0 - 1, x1 + 1):
                for y in range(y0 - 1, y1 + 1):
                    edge = x in (x0 - 1, x1) or y in (y0 - 1, y1)
                    corner = x in (x0 - 1, x1) and y in (y0 - 1, y1)
                    if edge and not (corner and round_corners):
                        self.put(x, y, z, c)
                    elif corner and round_corners:
                        # fill the inner diagonal so the round corner stays closed
                        self.put(x + (1 if x == x0 - 1 else -1), y + (1 if y == y0 - 1 else -1), z, c)

    def save(self, name):
        data = bytearray(self.w * self.d * self.h * 3)
        for (x, y, z), c in self.v.items():
            # one flat step per two layers, .9 at the foot to 1.04 at the top
            f = .9 + .14 * (z // 2) / max(1, (self.h - 1) // 2)
            i = 3 * ((z * self.d + y) * self.w + x)
            data[i:i + 3] = bytes(max(8, min(255, round(q * f))) for q in c)
        OUT.mkdir(parents=True, exist_ok=True)
        (OUT / (name + ".cub")).write_bytes(struct.pack("<3i", self.w, self.d, self.h) + data)


FELT = (150, 92, 44)
FELT_DARK = (104, 60, 28)
BAND = (66, 38, 20)
FEATHER = (226, 48, 30)
FEATHER_TIP = (255, 236, 200)


def trail_hat():
    w, d, h, x0, x1, y0, y1, seat, top = FIT["trail-hat"]
    m = Model(w, d, h)
    # Brim: one layer, one voxel beyond the crown at the sides and back and two
    # over the brow (+Y is the face), with its corners cut.
    for x in range(x0 - 2, x1 + 2):
        for y in range(y0 - 2, y1 + 3):
            dx = min(x - (x0 - 2), (x1 + 1) - x)
            dy = min(y - (y0 - 2), (y1 + 2) - y)
            if not (dx == 0 and dy == 0):
                m.put(x, y, 0, FELT_DARK)
    # Crown walls just outside the fit box; the band sits on the brim. The
    # last wall layer steps in by one so the crown is rounded, not a box.
    m.ring(x0, y0, x1, y1, 1, top - 1, FELT)
    m.ring(x0, y0, x1, y1, 1, 3, BAND)
    m.ring(x0 + 1, y0 + 1, x1 - 1, y1 - 1, top - 1, top, FELT)
    m.box(x0, y0, top - 1, x0 + 1, y1, top, FELT)
    m.box(x1 - 1, y0, top - 1, x1, y1, top, FELT)
    m.box(x0, y0, top - 1, x1, y0 + 1, top, FELT)
    m.box(x0, y1 - 1, top - 1, x1, y1, top, FELT)
    # Closed top with a pinched crease front to back.
    m.box(x0 + 1, y0 + 1, top, x1 - 1, y1 - 1, top + 1, FELT)
    cx = (x0 + x1) // 2
    for y in range(y0 + 2, y1 - 2):
        for x in (cx - 1, cx):
            m.v.pop((x, y, top), None)
            m.put(x, y, top - 1, FELT_DARK)
    # A red trail feather tucked in the band on the left side, swept back.
    for i, (y, z) in enumerate(((y1 - 4, 2), (y1 - 5, 3), (y1 - 6, 4), (y1 - 7, 5), (y1 - 8, 5), (y1 - 9, 6))):
        m.put(x0 - 2, y, z, FEATHER_TIP if i >= 4 else FEATHER)
    m.save("trail-hat")


CLOTH = (24, 104, 214)
CLOTH_LIGHT = (92, 160, 255)
DOT = (240, 244, 255)


def river_bandanna():
    w, d, h, x0, x1, y0, y1, seat, top = FIT["river-bandanna"]
    m = Model(w, d, h)
    m.ring(x0, y0, x1, y1, 0, 3, CLOTH)
    # white spots along the band
    for x in range(x0, x1, 3):
        m.put(x, y1, 1, DOT)
    for y in range(y0 + 1, y1, 3):
        m.put(x0 - 1, y, 1, DOT)
        m.put(x1, y, 1, DOT)
    # knot at the back of the head and two loose tails
    cx = (x0 + x1) // 2
    m.box(cx - 1, y0 - 2, 1, cx + 1, y0 - 1, 3, CLOTH_LIGHT)
    for i, (dx, y, z) in enumerate(((-2, y0 - 3, 1), (-2, y0 - 4, 0), (-3, y0 - 5, 0), (1, y0 - 3, 1), (2, y0 - 4, 0), (2, y0 - 5, 0))):
        m.put(cx + dx, y, z, CLOTH if i % 3 else CLOTH_LIGHT)
    m.save("river-bandanna")


BRASS = (214, 156, 40)
BRASS_DARK = (150, 100, 24)
GLASS = (170, 226, 255)


def brass_spectacles():
    w, d, h, *_ = FIT["brass-spectacles"]
    m = Model(w, d, h)
    front = d - 1
    for left in (1, 8):
        # 4x4 frame with a 2x2 lens; the lens sits a hair behind the rim
        for x in range(left, left + 5):
            for z in range(0, 4):
                edge = x in (left, left + 4) or z in (0, 3)
                corner = x in (left, left + 4) and z in (0, 3)
                if corner:
                    continue
                m.put(x, front, z, BRASS if edge else GLASS)
    # bridge above the nose
    m.put(6, front, 2, BRASS)
    m.put(7, front, 2, BRASS)
    # arms back to the ears
    for y in range(0, front):
        m.put(0, y, 2, BRASS_DARK)
        m.put(w - 1, y, 2, BRASS_DARK)
    m.put(0, front, 2, BRASS)
    m.put(w - 1, front, 2, BRASS)
    m.save("brass-spectacles")


VINE = (52, 140, 32)
PETALS = ((255, 214, 40), (255, 120, 170), (255, 255, 255), (190, 110, 255))
HEART = (255, 150, 0)


def wildflower_crown():
    w, d, h, x0, x1, y0, y1, seat, top = FIT["wildflower-crown"]
    m = Model(w, d, h)
    m.ring(x0, y0, x1, y1, 0, 1, VINE)
    spots = [(x, y0 - 1) for x in range(x0, x1, 3)] + [(x, y1) for x in range(x0 + 1, x1, 3)] + \
            [(x0 - 1, y) for y in range(y0 + 2, y1, 3)] + [(x1, y) for y in range(y0 + 1, y1, 3)]
    for i, (x, y) in enumerate(spots):
        petal = PETALS[i % len(PETALS)]
        m.put(x, y, 1, HEART)
        for dx, dy in ((1, 0), (-1, 0), (0, 1), (0, -1)):
            if (x + dx, y + dy, 0) in m.v or i % 2 == 0:
                m.put(x + dx, y + dy, 1, petal)
        m.put(x, y, 2, petal) if i % 3 == 0 else None
    m.save("wildflower-crown")


ANTLER = (222, 196, 150)
ANTLER_TIP = (255, 240, 214)
HEADBAND = (120, 64, 30)
RIBBON = (230, 30, 40)


def festival_antlers():
    w, d, h, x0, x1, y0, y1, seat, top = FIT["festival-antlers"]
    m = Model(w, d, h)
    m.ring(x0, y0, x1, y1, 0, 1, HEADBAND)
    cy = (y0 + y1) // 2
    for side in (-1, 1):
        bx = x0 - 1 if side < 0 else x1
        # beam rises from the band and leans outward, with three tines
        path = [(0, 1), (0, 2), (side, 3), (side, 4), (2 * side, 5), (2 * side, 6), (3 * side, 7),
                (3 * side, 8), (4 * side, 9), (4 * side, 10), (5 * side, 11)]
        for i, (dx, z) in enumerate(path):
            m.put(bx + dx, cy, z, ANTLER_TIP if i >= len(path) - 2 else ANTLER)
            m.put(bx + dx, cy - 1, z, ANTLER) if i < 3 else None
        for (dx, dy, z) in ((side, 1, 5), (side, 2, 6), (2 * side, 1, 8), (2 * side, 2, 9), (2 * side, 3, 10),
                            (5 * side, 0, 6), (6 * side, 0, 7)):
            m.put(bx + dx, cy + dy, z, ANTLER_TIP if z in (6, 7, 10) and dy != 1 else ANTLER)
        # a small ribbon bow at the root of each beam
        m.put(bx, cy + 1, 1, RIBBON)
        m.put(bx + side, cy + 1, 1, RIBBON)
    m.save("festival-antlers")


def main():
    trail_hat()
    river_bandanna()
    brass_spectacles()
    wildflower_crown()
    festival_antlers()


if __name__ == "__main__":
    main()
