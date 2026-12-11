"""Whole new bodies for Nova's field species, built on the native Alpha rigs.

Until 2.2.5 every field species was an Alpha animal with a small crest mounted on
its head. Here each species gets its own head, body, legs, wings or tail. Every
part keeps the canvas size of the rig part it replaces (dog-head2.cub,
porcupine-body.cub, ...) because Animation centres each part on its own canvas:
the same canvas keeps every joint pivot, walk swing and attack pose of the native
rig. The silhouettes, faces and colours are new.

Animation.cpp swaps these parts in for the species listed in FieldBodies.h; the
crest mount (WollayTravelArt.cpp) is skipped for them. Files are written as
additions/zz-nova-fieldcraft/models/body-<species>-<part>.cub and each has a
permanent row in model-slots.tsv.

Model space: +Y is the face, Z is up, X is across. Colours are Alpha's flat
material tones; each part is lit in clean two-layer bands like Alpha's own.
"""
import math
import struct
import sys
from pathlib import Path

OUT = Path(__file__).resolve().parents[1] / "additions" / "zz-nova-fieldcraft" / "models"


class Part(dict):
    def __init__(self, w, d, h):
        super().__init__()
        self.w, self.d, self.h = w, d, h

    # -- primitives (voxel-centre coordinates, 0-based) -------------------------
    def _fill(self, lo, hi, inside, c):
        for z in range(max(0, math.floor(lo[2])), min(self.h - 1, math.ceil(hi[2])) + 1):
            for y in range(max(0, math.floor(lo[1])), min(self.d - 1, math.ceil(hi[1])) + 1):
                for x in range(max(0, math.floor(lo[0])), min(self.w - 1, math.ceil(hi[0])) + 1):
                    if inside(x, y, z):
                        if c is None:
                            self.pop((x, y, z), None)
                        else:
                            self[x, y, z] = c

    def bead(self, p, r, c, only=None):
        a, b, e = p
        rx, ry, rz = r
        test = (lambda x, y, z: ((x - a) / rx) ** 2 + ((y - b) / ry) ** 2 + ((z - e) / rz) ** 2 <= 1)
        if only:
            base = test
            test = lambda x, y, z: base(x, y, z) and only(x, y, z)
        self._fill((a - rx, b - ry, e - rz), (a + rx, b + ry, e + rz), test, c)

    def box(self, lo, hi, c):
        self._fill(lo, hi, lambda x, y, z: True, c)

    def line(self, path, c):
        for (x, y, z, r), (X, Y, Z, R) in zip(path, path[1:]):
            u, v, w = X - x, Y - y, Z - z
            n = u * u + v * v + w * w
            if not n:
                continue
            reach = max(r, R)

            def inside(i, j, k, x=x, y=y, z=z, u=u, v=v, w=w, n=n, r=r, R=R):
                t = max(0, min(1, ((i - x) * u + (j - y) * v + (k - z) * w) / n))
                return (i - x - u * t) ** 2 + (j - y - v * t) ** 2 + (k - z - w * t) ** 2 <= (r + (R - r) * t) ** 2

            self._fill([min(p, q) - reach for p, q in ((x, X), (y, Y), (z, Z))],
                       [max(p, q) + reach for p, q in ((x, X), (y, Y), (z, Z))], inside, c)

    def put(self, x, y, z, c):
        x, y, z = int(round(x)), int(round(y)), int(round(z))
        if 0 <= x < self.w and 0 <= y < self.d and 0 <= z < self.h:
            if c is None:
                self.pop((x, y, z), None)
            else:
                self[x, y, z] = c

    def recolor(self, test, c):
        for k in list(self):
            if test(*k):
                self[k] = c(self[k]) if callable(c) else c

    def surface(self, x, y, z):
        return (x, y, z) in self and any((x + dx, y + dy, z + dz) not in self for dx, dy, dz in
                                         ((1, 0, 0), (-1, 0, 0), (0, 1, 0), (0, -1, 0), (0, 0, 1), (0, 0, -1)))

    def mirror(self):
        """Copy the +X half onto the -X half so the part is symmetric about the centre."""
        for (x, y, z), c in list(self.items()):
            mx = self.w - 1 - x
            if x > (self.w - 1) / 2:
                self[mx, y, z] = c

    def save(self, name, out=None):
        assert self, name
        out = out or OUT
        bands = max(1, (self.h + 1) // 2)
        data = bytearray(self.w * self.d * self.h * 3)
        for (x, y, z), c in self.items():
            f = .9 + .14 * (z // 2) / max(1, bands - 1)
            i = 3 * ((z * self.d + y) * self.w + x)
            data[i:i + 3] = bytes(max(8, min(255, round(q * f))) for q in c)
        out.mkdir(parents=True, exist_ok=True)
        (out / name).write_bytes(struct.pack("<3i", self.w, self.d, self.h) + data)


def shade(c, k):
    return tuple(max(8, min(255, round(v * k))) for v in c)


EYE = (17, 17, 17)
WHITE = (255, 255, 255)
CANVAS = {  # rig part canvases from the owned Alpha data (data1.db)
    "porcupine": {"body": (12, 20, 16), "foot": (8, 12, 8)},
    "terrier": {"head": (18, 16, 16), "body": (14, 16, 8), "foot": (7, 6, 8), "hand": (7, 6, 8), "tail": (4, 5, 10)},
    "bunny": {"body": (12, 20, 14), "foot": (8, 12, 8)},
    "owl": {"head": (16, 13, 17), "foot": (5, 4, 2), "wing": (14, 18, 1)},
    "alpaca": {"head": (20, 15, 23), "body": (8, 15, 8), "foot": (7, 6, 8), "hand": (7, 6, 8)},
    "pig": {"head": (12, 13, 11), "body": (10, 18, 9), "foot": (7, 6, 3)},
    "fly": {"head": (12, 12, 12), "body": (11, 11, 15), "foot": (1, 9, 6), "wing": (8, 12, 1)},
    "bat": {"head": (10, 10, 14), "body": (11, 11, 17), "foot": (3, 6, 7), "wing": (12, 15, 1)},
    "cat": {"head": (14, 15, 10), "body": (14, 16, 8), "foot": (7, 6, 8), "hand": (7, 6, 8), "tail": (4, 5, 10)},
    "rockling": {"head": (14, 12, 16), "hand": (7, 8, 6), "foot": (7, 9, 4)},
    "duckbill": {"head": (12, 16, 11), "body": (10, 19, 9), "foot": (7, 6, 4), "tail": (4, 5, 10)},
    "turtle": {"head": (12, 15, 11), "body": (21, 21, 14), "foot": (8, 9, 10)},
    "peacock": {"head": (14, 22, 40), "body": (29, 22, 26), "foot": (3, 7, 15)},
    "crab": {"head": (10, 10, 10), "body": (14, 14, 14), "foot": (3, 9, 6), "hand": (7, 9, 5)},
    "mosquito": {"head": (12, 14, 14), "body": (11, 11, 17), "foot": (1, 9, 6), "wing": (8, 12, 1)},
    "frog": {"head": (12, 13, 11), "body": (14, 14, 8), "foot": (8, 12, 8), "hand": (4, 6, 5)},
    "plant": {"head": (12, 12, 16), "body": (14, 14, 8), "foot": (8, 8, 7), "hand": (7, 9, 4)},
}


def new(rig, part):
    return Part(*CANVAS[rig][part])


# ---------------------------------------------------------------- woodland (90-99)
def bramble_needleback():
    """A low hedgehog of bramble: green thorn canes and red hips over a brown dome."""
    HIDE, BELLY, SNOUT, CANE, CANE_D, HIP, LEAF = (96, 58, 32), (196, 150, 98), (226, 178, 128), (88, 150, 30), (52, 98, 22), (226, 24, 36), (60, 196, 30)
    b = new("porcupine", "body")
    b.bead((5.5, 8.5, 5), (5.4, 8.2, 5), HIDE)
    b.bead((5.5, 9, 2.5), (4.6, 7.2, 2.6), BELLY, only=lambda x, y, z: z < 3)
    # snout and face
    b.bead((5.5, 15.5, 4.5), (3.4, 3.6, 3.2), SNOUT)
    b.line([(5.5, 16, 4, 2.0), (5.5, 19, 3.5, 1.1)], SNOUT)
    b.put(5, 19, 4, EYE); b.put(6, 19, 4, EYE)
    for x in (3, 8):
        b.put(x, 17, 6, EYE); b.put(x, 17, 7, None if (x, 17, 7) not in b else HIDE)
    # bramble canes: arched strokes raking back over the dome, with thorns and hips
    canes = [((2.5, 12, 7), (0.5, 7, 12), (1, 2, 11)), ((5.5, 13, 9), (5.5, 7, 15), (5.5, 1, 12)),
             ((8.5, 12, 7), (10.5, 7, 12), (10, 2, 11)), ((4, 9, 9), (3, 3, 14), (2.5, 0, 10)),
             ((7, 9, 9), (8, 3, 14), (8.5, 0, 10))]
    for i, (a, m, e) in enumerate(canes):
        b.line([(a[0], a[1], a[2], 1.0), (m[0], m[1], m[2], .8), (e[0], e[1], e[2], .55)], CANE if i % 2 else CANE_D)
        b.put(round(m[0]), round(m[1]) + 1, round(m[2]) + 1, CANE_D)
        b.bead(e, (1.0, 1.0, 1.0), HIP)
    for x, y, z in ((1, 10, 9), (10, 10, 9), (5, 5, 13)):
        b.box((x, y, z), (x + 1, y, z), LEAF)
    b.save("body-bramble-needleback-body.cub")
    f = new("porcupine", "foot")
    f.bead((3.5, 5.5, 2.5), (3.3, 4.6, 2.6), HIDE)
    f.box((1, 9, 0), (6, 10, 1), BELLY)
    for x in (1, 3, 4, 6):
        f.put(x, 11, 0, (240, 230, 210))
    f.save("body-bramble-needleback-foot.cub")


def moss_ring_badger():
    """A broad striped badger with a living ring of moss and starflowers round its middle."""
    COAT, COAT_D, BLACK, STRIPE, NOSE, MOSS, MOSS_L, BLOOM = (150, 150, 156), (104, 102, 112), (34, 32, 38), (250, 250, 246), (30, 20, 26), (60, 156, 28), (110, 200, 40), (255, 250, 190)
    h = new("terrier", "head")
    # wedge: wide skull tapering to a long snout at +Y
    h.bead((8.5, 6, 6), (6.2, 4.6, 4.6), STRIPE)
    h.line([(8.5, 7, 5.5, 4.6), (8.5, 12.5, 4.5, 2.6), (8.5, 15, 4, 1.6)], STRIPE)
    # two black masks from the nose over the eyes to the ears
    h.recolor(lambda x, y, z: abs(x - 8.5) in (2.5, 3.5, 4.5) and z >= 4 and y >= 3, BLACK)
    h.recolor(lambda x, y, z: abs(x - 8.5) <= 1.5 and z <= 2, COAT)
    h.recolor(lambda x, y, z: abs(x - 8.5) >= 5.5, COAT)
    for x in (3, 14):
        h.bead((x, 3, 9), (1.4, 1.0, 1.4), BLACK)
    h.box((8, 15, 4), (9, 15, 5), NOSE)
    for x in (5, 12):
        h.put(x, 11, 7, EYE); h.put(x, 11, 6, EYE)
    h.save("body-moss-ring-badger-head.cub")
    b = new("terrier", "body")
    b.bead((6.5, 8, 4), (5.0, 7.0, 3.6), COAT)
    b.recolor(lambda x, y, z: z == 0, BLACK)
    b.recolor(lambda x, y, z: z >= 7, COAT_D)
    # the moss ring, with a few white starflowers
    b.recolor(lambda x, y, z: 6 <= y <= 9 and b.surface(x, y, z), MOSS)
    b.recolor(lambda x, y, z: 7 <= y <= 8 and z >= 6, MOSS_L)
    for x, y, z in ((2, 7, 4), (11, 8, 4), (6, 6, 7), (8, 9, 7)):
        if (x, y, z) in b:
            b[x, y, z] = BLOOM
    b.save("body-moss-ring-badger-body.cub")
    for part in ("hand", "foot"):
        p = new("terrier", part)
        p.box((2, 1, 1), (4, 4, 7), BLACK)
        p.box((2, 1, 5), (4, 4, 7), COAT_D)
        p.box((1, 1, 0), (5, 5, 1), BLACK)
        for x in (1, 3, 5):
            p.put(x, 5, 0, (220, 214, 196))
        p.save("body-moss-ring-badger-%s.cub" % part)
    t = new("terrier", "tail")
    t.line([(1.5, 4, 1, 1.3), (1.5, 2.5, 3.5, 1.1), (1.5, 2, 5, .7)], COAT)
    t.put(1, 2, 5, COAT_D); t.put(2, 2, 5, COAT_D)
    t.save("body-moss-ring-badger-tail.cub")


def barrow_pika():
    """A round chalk-grey pika: no long ears, two round discs, tiny white claws."""
    FUR, FUR_D, CHALK, EAR, NOSE = (210, 196, 176), (150, 132, 116), (246, 244, 236), (236, 170, 170), (226, 110, 130)
    b = new("bunny", "body")
    b.bead((5.5, 8, 5), (5.3, 7.2, 5), FUR)
    b.bead((5.5, 13.5, 5.5), (4.6, 4.4, 4.4), FUR)
    b.recolor(lambda x, y, z: z >= 8 and y < 12, FUR_D)
    b.bead((5.5, 15, 3.5), (3, 3, 2.4), CHALK)
    for x in (2, 9):
        b.bead((x if x > 5 else x + .5, 12.5, 10), (1.8, .8, 1.8), FUR_D)
        b.put(x, 13, 10, EAR)
    b.put(5, 18, 5, NOSE); b.put(6, 18, 5, NOSE)
    for x in (3, 8):
        b.put(x, 17, 6, EYE); b.put(x, 17, 7, EYE)
    b.save("body-barrow-pika-body.cub")
    f = new("bunny", "foot")
    f.bead((3.5, 6, 2), (2.8, 4, 2.1), FUR_D)
    for x in (2, 3, 4, 5):
        f.put(x, 10, 0, CHALK)
    f.save("body-barrow-pika-foot.cub")


def moonveil_owl():
    """A silver-blue owl behind a pale veil of face feathers, with a golden crescent."""
    PLUME, PLUME_D, VEIL, RIM, IRIS, BEAK, MOON, TALON = (130, 146, 210), (78, 88, 150), (236, 236, 250), (60, 56, 96), (255, 180, 0), (240, 190, 60), (255, 214, 40), (250, 170, 40)
    h = new("owl", "head")
    h.bead((7.5, 6, 8), (7.4, 5.8, 8), PLUME)
    h.recolor(lambda x, y, z: (z % 3 == 0) and y < 6, PLUME_D)
    # the veil: a pale heart-shaped face disc on the upper front
    h.recolor(lambda x, y, z: y >= 9 and z >= 7 and ((x - 7.5) ** 2 / 36 + (z - 11) ** 2 / 25) <= 1, VEIL)
    for x in (4.5, 10.5):
        h.bead((x, 11.5, 11), (1.6, 1.2, 1.6), RIM, only=lambda X, Y, Z: Y >= 11)
        h.put(round(x), 12, 11, IRIS)
    h.put(7, 12, 9, BEAK); h.put(8, 12, 9, BEAK); h.put(7, 12, 8, BEAK)
    # ear tufts and the crescent mark on the breast
    for x in (2, 13):
        h.line([(x, 6, 14, 1.0), (x + (-1 if x < 7 else 1), 5, 16, .6)], PLUME_D)
    for x, z in ((6, 5), (7, 4), (8, 4), (9, 5), (9, 6)):
        h.put(x, 12, z, MOON)
    h.save("body-moonveil-owl-head.cub")
    f = new("owl", "foot")
    f.box((0, 0, 0), (4, 3, 1), TALON)
    for x in (0, 2, 4):
        f.put(x, 3, 0, (60, 40, 20))
    f.save("body-moonveil-owl-foot.cub")
    w = new("owl", "wing")
    for y in range(18):
        span = 10 if y < 12 else 10 - (y - 11) * 1.4
        for x in range(3, 3 + max(2, round(span))):
            w.put(x, y, 0, PLUME if (x + y) % 5 else PLUME_D)
    for y in range(0, 18, 3):
        w.put(3 + max(2, round(10 if y < 12 else 10 - (y - 11) * 1.4)) - 1, y, 0, VEIL)
    w.save("body-moonveil-owl-wing.cub")


def rowan_crown_hart():
    """A red deer whose branching antlers carry clusters of rowan berries."""
    HIDE, HIDE_D, THROAT, SPOT, NOSE, ANTLER, ANTLER_T, BERRY, LEAF, HOOF = (176, 84, 38), (122, 56, 28), (250, 238, 214), (255, 236, 200), (40, 24, 20), (226, 196, 150), (255, 236, 206), (232, 30, 30), (70, 170, 30), (44, 30, 26)
    h = new("alpaca", "head")
    # neck rising from the shoulders, head reaching forward
    h.line([(9.5, 4, 1, 3.0), (9.5, 6.5, 8, 2.7), (9.5, 8, 12, 2.6)], HIDE)
    h.bead((9.5, 8.5, 13.5), (3.1, 3.2, 2.9), HIDE)
    h.line([(9.5, 9, 13, 2.4), (9.5, 13, 12, 1.6)], HIDE)
    h.recolor(lambda x, y, z: y >= 7 and z <= 10, THROAT)
    h.recolor(lambda x, y, z: y >= 12, HIDE_D)
    h.put(9, 14, 12, NOSE); h.put(10, 14, 12, NOSE)
    for x in (7, 12):
        h.put(x, 10, 14, EYE)
        h.line([(x, 7, 15, .8), (x + (-2 if x < 9 else 2), 6, 16.5, .6)], HIDE_D)
    # antlers: beams up and back, three tines each, berries on the tines
    for s in (-1, 1):
        cx = 9.5 + s * 1.5
        beam = [(cx, 8, 16, .9), (cx + s * 2.5, 7, 18.5, .8), (cx + s * 4.5, 6, 20.5, .7), (cx + s * 6, 5, 22, .6)]
        h.line(beam, ANTLER)
        for (x, y, z), (X, Y, Z) in (((cx + s * 2.5, 7, 18.5), (cx + s * 2, 10, 20.5)),
                                     ((cx + s * 4.5, 6, 20.5), (cx + s * 4, 9, 22)),
                                     ((cx + s * 4.5, 6, 20.5), (cx + s * 7, 7, 21))):
            h.line([(x, y, z, .6), (X, Y, Z, .5)], ANTLER_T)
            h.bead((X, Y, Z - 1), (.9, .9, .9), BERRY)
        h.put(round(cx + s * 3.5), 7, 19, LEAF)
    h.save("body-rowan-crown-hart-head.cub")
    b = new("alpaca", "body")
    b.bead((3.5, 7, 4), (3.6, 7.2, 3.6), HIDE)
    b.recolor(lambda x, y, z: z >= 6, HIDE_D)
    b.recolor(lambda x, y, z: z <= 1, THROAT)
    b.recolor(lambda x, y, z: y <= 1, THROAT)
    for x, y, z in ((0, 4, 5), (7, 6, 5), (1, 9, 6), (6, 10, 6), (2, 12, 6), (5, 3, 7), (3, 8, 7)):
        if (x, y, z) in b:
            b[x, y, z] = SPOT
    b.save("body-rowan-crown-hart-body.cub")
    for part in ("hand", "foot"):
        p = new("alpaca", part)
        p.box((2, 1, 2), (4, 3, 7), HIDE)
        p.box((2, 1, 0), (4, 3, 1), HOOF)
        p.save("body-rowan-crown-hart-%s.cub" % part)


def wild_honey_boar():
    """A bristled forest boar with white tusks, a black ridge mane and honey on its back."""
    HIDE, HIDE_D, MANE, SNOUT, TUSK, HONEY, HONEY_L, HOOF = (110, 70, 40), (74, 46, 28), (34, 24, 20), (190, 140, 120), (250, 246, 226), (255, 166, 0), (255, 214, 60), (30, 24, 22)
    h = new("pig", "head")
    h.bead((5.5, 5, 5), (5.3, 4.8, 4.6), HIDE)
    h.line([(5.5, 7, 4.5, 3.6), (5.5, 11.5, 3.5, 2.4)], HIDE)
    h.box((4, 12, 2), (7, 12, 5), SNOUT)
    h.put(4, 12, 3, EYE); h.put(7, 12, 3, EYE)
    for x in (2, 9):
        h.line([(x, 10, 2, .6), (x + (-1 if x < 5 else 1), 11, 5, .5)], TUSK)
        h.put(x + (-1 if x < 5 else 1), 8, 7, EYE)
        h.line([(x, 2, 8, 1.1), (x + (-1 if x < 5 else 1), 1, 10, .6)], HIDE_D)
    h.line([(5.5, 1, 9.5, 1.0), (5.5, 5, 10, .9)], MANE)
    h.save("body-wild-honey-boar-head.cub")
    b = new("pig", "body")
    b.bead((4.5, 8.5, 4.2), (4.6, 7.8, 4.3), HIDE)
    b.recolor(lambda x, y, z: z <= 1, HIDE_D)
    b.line([(4.5, 15, 8, 1.0), (4.5, 3, 7.6, .8)], MANE)
    for x, y, r in ((2, 10, 1.6), (7, 6, 1.4), (3, 4, 1.2), (6.5, 12, 1.2)):
        b.bead((x, y, 7.4), (r, r * 1.2, 1.2), HONEY, only=lambda X, Y, Z: (X, Y, Z) in b)
    b.recolor(lambda x, y, z: b[x, y, z] == HONEY and z >= 8, HONEY_L)
    for x, y in ((0, 10), (9, 6)):
        b.line([(x, y, 6, .6), (x, y, 3, .6)], HONEY)
    b.save("body-wild-honey-boar-body.cub")
    f = new("pig", "foot")
    f.box((2, 1, 1), (4, 4, 2), HIDE_D)
    f.box((2, 1, 0), (4, 4, 0), HOOF)
    f.save("body-wild-honey-boar-foot.cub")


def briar_lacewing():
    """A slender bright green lacewing with gold eyes and veined, holed wings."""
    GREEN, GREEN_D, GOLD, GOLD_D, ANT, VEIN, PANE = (90, 210, 40), (40, 130, 30), (255, 210, 40), (200, 130, 0), (150, 230, 90), (40, 120, 40), (190, 250, 200)
    h = new("fly", "head")
    h.bead((5.5, 6, 5), (2.6, 2.8, 2.6), GREEN)
    for x in (3, 8):
        h.bead((x, 7, 5.5), (1.6, 1.8, 1.8), GOLD)
        h.put(x, 8, 6, GOLD_D)
    for s in (-1, 1):
        h.line([(5.5 + s, 7, 7, .5), (5.5 + s * 2.5, 9, 10, .5), (5.5 + s * 3.5, 11, 11, .5)], ANT)
    h.put(5, 8, 4, GREEN_D); h.put(6, 8, 4, GREEN_D)
    h.save("body-briar-lacewing-head.cub")
    b = new("fly", "body")
    b.bead((5, 6, 11), (2.6, 2.6, 2.8), GREEN)
    b.line([(5, 5.5, 9, 2.1), (5, 4.5, 5, 1.8), (5, 4, 1, 1.0)], GREEN)
    b.recolor(lambda x, y, z: z < 9 and z % 2 == 0, GREEN_D)
    b.save("body-briar-lacewing-body.cub")
    f = new("fly", "foot")
    for y, z in ((1, 5), (2, 4), (3, 3), (4, 2), (5, 1), (6, 0)):
        f.put(0, y, z, GREEN_D)
    f.save("body-briar-lacewing-foot.cub")
    w = new("fly", "wing")
    for y in range(12):
        width = 7 if 2 <= y <= 9 else 5
        for x in range(0, width + 1):
            edge = x == 0 or x == width or y in (0, 11)
            vein = x % 3 == 0 or y % 3 == 0
            if edge or vein:
                w.put(x, y, 0, VEIN)
            elif (x * 7 + y * 3) % 4:
                w.put(x, y, 0, PANE)  # lace: some panes are left open
    w.save("body-briar-lacewing-wing.cub")


def foxglove_bellbat():
    """A plum bat whose head is a spotted foxglove bell; its wings end in petal scallops."""
    BELL, BELL_D, THROAT, SPOT, FACE, EAR, FUR, FUR_L, LEAF, BONE = (180, 60, 200), (120, 30, 150), (250, 226, 240), (130, 20, 110), (40, 26, 40), (255, 140, 190), (110, 56, 120), (170, 110, 170), (60, 170, 40), (80, 30, 90)
    h = new("bat", "head")
    # the bell opens toward the face
    h.bead((4.5, 4.5, 8), (4.4, 4.4, 4.8), BELL)
    h.bead((4.5, 7.5, 7.5), (3.2, 2.6, 3.4), None)
    h.bead((4.5, 6.5, 7.5), (3.0, 1.5, 3.2), THROAT, only=lambda x, y, z: (x, y, z) not in h)
    for x, z in ((3, 9), (6, 9), (4, 6), (5, 6), (2, 7), (7, 7)):
        h.put(x, 6, z, SPOT)
    h.bead((4.5, 6.5, 7), (1.6, 1.2, 1.6), FACE)
    h.put(4, 8, 7, EAR); h.put(5, 8, 7, EAR)
    h.put(3, 8, 8, (255, 230, 60)); h.put(6, 8, 8, (255, 230, 60))
    h.recolor(lambda x, y, z: z >= 11, BELL_D)
    for x in (1, 8):
        h.line([(x, 4, 12, .9), (x + (-1 if x < 4 else 1), 4, 13, .5)], EAR)
    h.save("body-foxglove-bellbat-head.cub")
    b = new("bat", "body")
    b.bead((5, 5.5, 8), (4.2, 3.8, 6.4), FUR)
    b.recolor(lambda x, y, z: y >= 8 and 4 <= z <= 12, FUR_L)
    b.recolor(lambda x, y, z: z >= 13, LEAF)
    b.save("body-foxglove-bellbat-body.cub")
    f = new("bat", "foot")
    f.box((1, 1, 3), (1, 2, 6), FUR)
    f.put(0, 2, 3, BONE); f.put(2, 2, 3, BONE)
    f.save("body-foxglove-bellbat-foot.cub")
    w = new("bat", "wing")
    for y in range(15):
        reach = 11 - abs(y - 6) * .7
        for x in range(0, max(2, round(reach)) + 1):
            scallop = x >= reach - 1 and (y % 3 == 0)
            if not scallop:
                w.put(x, y, 0, BELL if (x + y) % 4 else BELL_D)
    for y in (2, 6, 10):
        for x in range(0, 10):
            if (x, y, 0) in w:
                w[x, y, 0] = BONE
    w.save("body-foxglove-bellbat-wing.cub")


def midnight_pinecat():
    """A night-blue lynx with tufted ears, green eyes and pine-cone scales down its back."""
    COAT, COAT_L, RUFF, SCALE, SCALE_D, IRIS, NOSE, NEEDLE = (40, 46, 100), (70, 80, 150), (210, 210, 236), (160, 100, 40), (110, 64, 26), (90, 255, 90), (230, 140, 160), (40, 150, 60)
    h = new("cat", "head")
    h.bead((6.5, 5, 4.5), (5.8, 4.8, 4.2), COAT)
    h.bead((6.5, 8.5, 3), (2.6, 2.2, 2.0), RUFF)
    for x in (2, 11):
        h.bead((x + (.5 if x < 6 else -.5), 7, 3), (1.6, 1.8, 1.8), RUFF)
        h.line([(x + (1 if x < 6 else -1), 3, 7.5, 1.3), (x, 3, 9, .5)], COAT)
        h.put(x, 3, 9, EYE)
    for x in (4, 9):
        h.put(x, 9, 5, IRIS); h.put(x, 9, 6, IRIS)
    h.put(6, 10, 4, NOSE); h.put(7, 10, 4, NOSE)
    h.save("body-midnight-pinecat-head.cub")
    b = new("cat", "body")
    b.bead((6.5, 7.5, 3.8), (3.8, 7.4, 3.6), COAT)
    b.recolor(lambda x, y, z: z <= 1, COAT_L)
    for y in range(1, 14, 2):
        for x in range(3, 11):
            if b.surface(x, y, 6) or b.surface(x, y, 7):
                z = 7 if (x, y, 7) in b else 6
                b[x, y, z] = SCALE if (x + y // 2) % 2 else SCALE_D
    b.save("body-midnight-pinecat-body.cub")
    for part in ("hand", "foot"):
        p = new("cat", part)
        p.box((2, 1, 1), (4, 4, 7), COAT)
        p.box((1, 1, 0), (5, 5, 1), COAT_L)
        p.save("body-midnight-pinecat-%s.cub" % part)
    t = new("cat", "tail")
    t.line([(1.5, 4, 0, 1.0), (1.5, 2.5, 4, 1.5), (1.5, 2, 8, 1.4)], COAT)
    for z in (7, 8, 9):
        t.put(0, 2, z, NEEDLE); t.put(3, 2, z, NEEDLE)
    t.put(1, 1, 9, NEEDLE)
    t.save("body-midnight-pinecat-tail.cub")


def old_stumpwalker():
    """A walking tree stump: ringed cut top, moss, a red toadstool, ember eyes in the bark."""
    BARK, BARK_D, RING, RING_D, MOSS, CAP, DOT, EMBER, HOLLOW, ROOT = (110, 70, 40), (76, 48, 28), (226, 180, 110), (180, 130, 70), (70, 170, 40), (226, 30, 30), (255, 250, 240), (255, 170, 20), (30, 20, 16), (96, 62, 38)
    h = new("rockling", "head")
    for z in range(0, 13):
        r = 6.2 - (z > 10) * .6
        h.bead((6.5, 5.5, z), (r, 5.2, .6), BARK)
    h.recolor(lambda x, y, z: (x + z) % 4 == 0 and h.surface(x, y, z), BARK_D)
    # the sawn top with its growth rings
    for (x, y, z) in list(h):
        if z == 12:
            d = math.hypot(x - 6.5, (y - 5.5) * 1.15)
            h[x, y, z] = RING_D if round(d) % 2 else RING
    for x, y in ((2, 2), (3, 2), (10, 3), (11, 8), (2, 8), (3, 9)):
        h.put(x, y, 13, MOSS)
    # toadstool
    h.box((9, 6, 13), (9, 6, 13), RING)
    h.bead((9, 6, 14.5), (2.0, 2.0, 1.1), CAP)
    h.put(8, 6, 15, DOT); h.put(10, 7, 15, DOT)
    # face in the bark
    for x in (4, 9):
        h.box((x, 10, 7), (x + 1, 11, 8), HOLLOW)
        h.put(x, 11, 7, EMBER); h.put(x + 1, 11, 7, EMBER)
    h.box((5, 10, 3), (8, 11, 4), HOLLOW)
    h.save("body-old-stumpwalker-head.cub")
    hand = new("rockling", "hand")
    hand.line([(3, 1, 3, 1.8), (3, 5, 3, 1.3), (3, 7, 4, .8)], BARK)
    hand.line([(3, 5, 3, .8), (5.5, 6, 5, .6)], BARK_D)
    hand.line([(3, 4, 3, .7), (0.5, 6, 4, .6)], BARK_D)
    hand.put(6, 6, 5, MOSS); hand.put(0, 7, 4, MOSS)
    hand.save("body-old-stumpwalker-hand.cub")
    foot = new("rockling", "foot")
    foot.bead((3, 4, 2), (2.6, 3.0, 2.0), BARK)
    for x, y in ((0, 8), (6, 8), (0, 1), (6, 0), (3, 8)):
        foot.line([(3, 4, 1, 1.0), (x, y, 0, .6)], ROOT)
    foot.save("body-old-stumpwalker-foot.cub")


SPECIES = {
    90: ("bramble-needleback", "porcupine", bramble_needleback),
    91: ("moss-ring-badger", "terrier", moss_ring_badger),
    92: ("barrow-pika", "bunny", barrow_pika),
    93: ("moonveil-owl", "owl", moonveil_owl),
    94: ("rowan-crown-hart", "alpaca", rowan_crown_hart),
    95: ("wild-honey-boar", "pig", wild_honey_boar),
    96: ("briar-lacewing", "fly", briar_lacewing),
    97: ("foxglove-bellbat", "bat", foxglove_bellbat),
    98: ("midnight-pinecat", "cat", midnight_pinecat),
    99: ("old-stumpwalker", "rockling", old_stumpwalker),
}


def _regions():
    # Habitat modules import this module for Part/new/EYE; they join SPECIES on first use.
    import field_bodies_wetland
    import field_bodies_more
    from field_bodies_dims import CANVAS as ALPHA
    for rig, parts in ALPHA.items():
        CANVAS.setdefault(rig, dict(parts))
    SPECIES.update(field_bodies_wetland.SPECIES)
    for index, (slug, rig, build) in field_bodies_more.SPECS.items():
        SPECIES[index] = (slug, rig, (lambda b, n: lambda: b(n))(build, slug))


def files():
    """Every model filename this tool writes, in the order of their slot rows."""
    _regions()
    names = []
    for index, (slug, rig, _) in sorted(SPECIES.items()):
        for part in CANVAS[rig]:
            names.append("body-%s-%s.cub" % (slug, part))
    names += ["body-spectral-koi-body.cub", "body-spectral-koi-tail.cub"]
    return names


def generate(out=OUT):
    global OUT
    OUT = out
    _regions()
    for _, _, build in SPECIES.values():
        build()
    import field_bodies_more
    field_bodies_more.spectral_koi_body(OUT)


if __name__ == "__main__":
    # Run through the importable module so the habitat files share one OUT.
    import field_bodies
    field_bodies.generate(Path(sys.argv[1]) if len(sys.argv) > 1 else field_bodies.OUT)
