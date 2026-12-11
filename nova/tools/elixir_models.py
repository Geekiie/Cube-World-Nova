"""Carve the eight brewed potions' bottles (patch 748, ElixirItems.h). No game files required.

    python elixir_models.py            writes additions/zz-nova-fieldcraft/models/elixir-*.cub and gives each
                                       a permanent slot in model-slots.tsv (a file already listed keeps its slot)
    python elixir_models.py --sheet P  also writes a preview sheet to P (needs Pillow)

Alpha's own potions (life, mana, cactus, and the unused potion of stone armor) are a cork, a neck of pale
glass and a body whose colour darkens toward the foot. Each bottle here keeps that and has a silhouette of
its own, so no two can be mistaken in the bag, in the hand or on an apothecary's shelf:

    antidote    a round herbalist's flask of cloudy green with a sprig tied at the neck
    fireward    a tall facetted bottle like an icicle, pale blue under a cap of frost
    frostward   a wide conical flask glowing from ember red to yellow, sealed with red wax
    ironhide    a square, banded and riveted jar of bark brown with a window of amber resin
    spellward   a violet orb inside a golden ring, on a long thin neck
    might       a dark red amphora with two iron handles
    swiftness   a slim fizzing vial with a pair of small white wings
    hawkeye     a flat golden canteen with an eye on each face
"""
import argparse
import math
import struct
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1] / "additions" / "zz-nova-fieldcraft"
OWNER = "zz-nova-fieldcraft"
CORK = (186, 106, 48)
CORK_DARK = (150, 82, 40)
GLASS = (226, 240, 244)
GLASS_SHADE = (196, 216, 224)


class Model:
    def __init__(self, w, d, h):
        self.w, self.d, self.h = w, d, h
        self.vox = {}
        self.cx, self.cy = w // 2, d // 2

    def put(self, x, y, z, color):
        assert 0 <= x < self.w and 0 <= y < self.d and 0 <= z < self.h, (x, y, z)
        self.vox[(x, y, z)] = tuple(max(1, min(255, int(round(v)))) for v in color)

    def disc(self, z, r, color, diamond=False):
        """One layer round the bottle's axis: a stepped circle, or a diamond for a facetted bottle."""
        for dy in range(-r, r + 1):
            for dx in range(-r, r + 1):
                inside = abs(dx) + abs(dy) <= r if diamond else dx * dx + dy * dy <= (r + .5) ** 2
                if inside:
                    self.put(self.cx + dx, self.cy + dy, z, color(dx, dy) if callable(color) else color)

    def bytes(self):
        data = bytearray(self.w * self.d * self.h * 3)
        for (x, y, z), c in self.vox.items():
            i = 3 * (x + self.w * (y + self.d * z))
            data[i:i + 3] = bytes(c)
        return struct.pack("<iii", self.w, self.d, self.h) + bytes(data)


def mix(a, b, t):
    t = max(0.0, min(1.0, t))
    return tuple(a[i] + (b[i] - a[i]) * t for i in range(3))


def stopper(m, z, cork=CORK, dark=CORK_DARK, lip=GLASS, r=1):
    """A lip of glass and a cork of two layers, as Alpha stops a bottle."""
    m.disc(z, r + 1, lip)
    m.disc(z + 1, r, dark)
    m.disc(z + 2, r, cork)
    return z + 3


def antidote():
    m = Model(11, 11, 14)
    foot, top = (58, 122, 62), (150, 208, 118)
    radii = (3, 4, 5, 5, 5, 5, 4, 3)
    for z, r in enumerate(radii):
        base = mix(foot, top, z / 6)
        # cloudy: paler flecks drifting in the draught
        m.disc(z, r, lambda dx, dy, base=base, z=z: mix(base, (214, 236, 190), .55) if (dx * 3 + dy * 5 + z * 2) % 7 == 0 else base)
    m.disc(7, 3, GLASS_SHADE)
    m.disc(8, 1, GLASS)
    m.disc(9, 1, GLASS)
    # a twist of twine at the neck and a vervain sprig hanging from it
    for dx, dy in ((-2, 0), (2, 0), (0, -2), (0, 2), (-1, -1), (1, -1), (-1, 1), (1, 1)):
        m.put(m.cx + dx, m.cy + dy, 9, (176, 150, 96))
    # two leaves of the sprig stand up beside the cork, and its small lilac flower hangs over the shoulder
    for dx, z, c in ((2, 10, (84, 150, 72)), (3, 11, (104, 176, 84)), (3, 12, (84, 150, 72)), (-2, 10, (84, 150, 72)),
                     (-3, 11, (104, 176, 84)), (3, 8, (190, 160, 214)), (4, 7, (214, 190, 236))):
        m.put(m.cx + dx, m.cy, z, c)
    stopper(m, 10)
    return m


def fireward():
    m = Model(9, 9, 17)
    foot, top = (74, 138, 214), (188, 226, 255)
    radii = (1, 2, 3, 4, 4, 4, 4, 3, 3, 2, 2, 1)
    for z, r in enumerate(radii):
        base = mix(foot, top, z / 10)
        # the ridge of each facet catches the light
        m.disc(z, r, lambda dx, dy, base=base, r=r: mix(base, (240, 250, 255), .7) if abs(dx) + abs(dy) == r and (dx == 0 or dy == 0) else base, diamond=True)
    for z, dx, dy in ((3, 2, 1), (5, -1, 2), (6, 1, -2), (8, -2, 0), (4, -2, -1)):
        m.put(m.cx + dx, m.cy + dy, z, (255, 255, 255))  # flecks of frost
    m.disc(12, 1, GLASS, diamond=True)
    m.disc(13, 2, (244, 250, 255))  # a cap of frost
    m.disc(14, 2, (255, 255, 255), diamond=True)
    m.disc(15, 1, (206, 226, 240), diamond=True)
    m.put(m.cx, m.cy, 16, (172, 204, 232))
    return m


def frostward():
    m = Model(13, 13, 14)
    ember, flame, glow = (148, 34, 22), (240, 112, 30), (255, 214, 84)
    radii = (6, 6, 5, 5, 4, 4, 3, 2)
    for z, r in enumerate(radii):
        base = mix(ember, flame, z / 5) if z < 6 else mix(flame, glow, (z - 5) / 3)
        m.disc(z, r, lambda dx, dy, base=base, z=z: glow if z < 5 and (dx * 5 + dy * 3 + z * 4) % 11 == 0 else base)
    m.disc(8, 1, GLASS)
    m.disc(9, 1, GLASS)
    m.disc(10, 2, GLASS_SHADE)
    wax, wax_dark = (196, 40, 36), (150, 26, 30)
    m.disc(11, 1, wax_dark)
    m.disc(12, 1, wax)
    m.put(m.cx, m.cy, 13, wax)
    m.put(m.cx + 2, m.cy, 9, wax)   # a run of wax down the neck
    m.put(m.cx + 2, m.cy, 8, wax_dark)
    return m


def ironhide():
    m = Model(11, 11, 14)
    bark, bark_light, iron, rivet, amber = (112, 74, 44), (146, 98, 56), (96, 104, 112), (176, 184, 190), (232, 160, 48)
    for z in range(9):
        band = z in (1, 7)
        for dy in range(-4, 5):
            for dx in range(-4, 5):
                if abs(dx) == 4 and abs(dy) == 4:
                    continue  # the corners are cut, as Alpha cuts a cube's
                edge = abs(dx) == 4 or abs(dy) == 4
                color = iron if band else mix(bark, bark_light, z / 8)
                if band and edge and (abs(dx) == 3 or abs(dy) == 3):
                    color = rivet
                if not band and edge and 3 <= z <= 5 and abs(dx) <= 1 and abs(dy) <= 1 + 3 * (abs(dx) == 0):
                    color = amber if (dx, dy, z) != (0, 0, 4) else (255, 208, 96)
                if not band and edge and 3 <= z <= 5 and ((abs(dx) == 4 and abs(dy) <= 1) or (abs(dy) == 4 and abs(dx) <= 1)):
                    color = (255, 208, 96) if z == 4 and (dx == 0 or dy == 0) else amber
                m.put(m.cx + dx, m.cy + dy, z, color)
    for dy in range(-3, 4):
        for dx in range(-3, 4):
            if abs(dx) + abs(dy) < 6:
                m.put(m.cx + dx, m.cy + dy, 9, iron)
    m.disc(10, 1, GLASS_SHADE)
    m.disc(11, 2, iron)
    m.disc(12, 1, CORK_DARK)
    m.disc(13, 1, CORK)
    return m


def spellward():
    m = Model(13, 13, 18)
    foot, top, star, gold = (78, 44, 150), (184, 132, 240), (240, 226, 255), (232, 190, 72)
    radii = (2, 4, 4, 5, 5, 5, 4, 4, 2)
    for z, r in enumerate(radii):
        base = mix(foot, top, z / 8)
        m.disc(z, r, lambda dx, dy, base=base, z=z: star if (dx * 7 + dy * 3 + z * 5) % 13 == 0 else base)
    # the ring: a hoop of gold standing clear of the orb at its widest
    for dy in range(-6, 7):
        for dx in range(-6, 7):
            d = math.hypot(dx, dy)
            if 5.5 <= d <= 6.4:
                m.put(m.cx + dx, m.cy + dy, 4, gold if (dx + dy) % 3 else (255, 232, 140))
    for z in range(9, 13):
        m.disc(z, 0, (214, 190, 240))
    m.disc(13, 1, gold)
    m.disc(14, 0, CORK_DARK)
    m.disc(15, 1, (255, 232, 140))
    m.put(m.cx, m.cy, 16, star)
    m.put(m.cx, m.cy, 17, star)
    return m


def might():
    m = Model(15, 11, 15)
    foot, top, iron, mark = (104, 14, 22), (214, 44, 40), (62, 60, 66), (255, 150, 96)
    radii = (2, 3, 4, 5, 5, 5, 4, 3)
    for z, r in enumerate(radii):
        m.disc(z, r, mix(foot, top, z / 7))
    # a chevron on each face: the mark of a blow struck upward
    for face in (-1, 1):
        for dx, z in ((-2, 3), (-1, 4), (0, 5), (1, 4), (2, 3)):
            m.put(m.cx + dx, m.cy + face * (5 if z < 5 or dx == 0 else 5), z, mark)
    m.disc(8, 2, GLASS_SHADE)
    m.disc(9, 2, GLASS)
    m.disc(10, 2, GLASS)
    m.disc(11, 3, iron)
    m.disc(12, 2, CORK_DARK)
    m.disc(13, 2, CORK)
    for side in (-1, 1):
        for z in range(6, 11):
            m.put(m.cx + side * 6, m.cy, z, iron)
        m.put(m.cx + side * 5, m.cy, 6, iron)
        for dx in (3, 4, 5):
            m.put(m.cx + side * dx, m.cy, 10, iron)
    return m


def swiftness():
    m = Model(13, 9, 17)
    foot, top, wing, wing_shade = (54, 168, 112), (176, 255, 200), (250, 252, 255), (206, 222, 236)
    for z in range(11):
        base = mix(foot, top, z / 10)
        m.disc(z, 2, lambda dx, dy, base=base, z=z: (236, 255, 244) if (dx * 3 + dy * 7 + z * 4) % 9 == 0 and z > 1 else base)
    m.disc(11, 1, GLASS_SHADE)
    m.disc(12, 1, GLASS)
    stopper(m, 13)
    m.put(m.cx, m.cy, 16, CORK)
    # a wing on either side, swept up and back like a parrot's feather
    for side in (-1, 1):
        for dx, z, c in ((3, 6, wing_shade), (3, 7, wing), (4, 7, wing_shade), (4, 8, wing), (5, 8, wing), (5, 9, wing),
                         (6, 9, wing_shade), (6, 10, wing), (4, 9, wing), (3, 8, wing)):
            m.put(m.cx + side * dx, m.cy, z, c)
    return m


def hawkeye():
    m = Model(13, 7, 15)
    foot, top, iris, pupil = (190, 120, 20), (255, 226, 96), (150, 84, 20), (40, 28, 20)
    cz = 6
    for z in range(1, 12):
        for dx in range(-5, 6):
            d = math.hypot(dx, z - cz)
            if d > 5.4:
                continue
            half = 2 if d < 4.2 else 1  # thinner at the rim, like a lens
            for dy in range(-half, half + 1):
                color = mix(foot, top, (z - 1) / 10)
                if abs(dy) == 2:
                    if d < 1:
                        color = pupil
                    elif d < 2.4:
                        color = iris
                    elif 2.4 <= d < 3.3 and z > cz:
                        color = (255, 244, 170)  # the lid's highlight
                m.put(m.cx + dx, m.cy + dy, z, color)
    for dx in range(-2, 3):
        for dy in range(-1, 2):
            m.put(m.cx + dx, m.cy + dy, 0, (150, 96, 24))
    m.disc(12, 1, GLASS)
    m.disc(13, 1, CORK_DARK)
    m.disc(14, 1, CORK)
    return m


BOTTLES = {
    "elixir-antidote": antidote, "elixir-fireward": fireward, "elixir-frostward": frostward,
    "elixir-ironhide": ironhide, "elixir-spellward": spellward, "elixir-might": might,
    "elixir-swiftness": swiftness, "elixir-hawkeye": hawkeye,
}


def register(names):
    """Gives every file not yet in the public register the next free slot; returns the slots by name."""
    path = ROOT / "model-slots.tsv"
    text = path.read_text(encoding="utf-8")
    slots, used = {}, set()
    for line in text.splitlines():
        if not line or line.startswith("#"):
            continue
        slot, key = line.split("\t")
        used.add(int(slot))
        slots[key] = int(slot)
    added = []
    for name in names:
        key = f"{OWNER}/{name}.cub"
        if key in slots:
            continue
        slot = max(used) + 1
        used.add(slot)
        slots[key] = slot
        added.append(f"{slot}\t{key}")
    if added:
        newline = "\r\n" if "\r\n" in text else "\n"
        if not text.endswith(("\n", "\r")):
            text += newline
        path.write_bytes((text + newline.join(added) + newline).encode("utf-8"))
    return {name: slots[f"{OWNER}/{name}.cub"] for name in names}


def sheet(models, path):
    from PIL import Image
    scale, pad = 10, 8
    views = []
    for name, m in models.items():
        front = Image.new("RGB", (m.w * scale, m.h * scale), (40, 44, 52))
        side = Image.new("RGB", (m.d * scale, m.h * scale), (40, 44, 52))
        top = Image.new("RGB", (m.w * scale, m.d * scale), (40, 44, 52))
        for (x, y, z), c in sorted(m.vox.items(), key=lambda v: v[0][1]):          # nearest y last
            front.paste(c, (x * scale, (m.h - 1 - z) * scale, (x + 1) * scale, (m.h - z) * scale))
        for (x, y, z), c in sorted(m.vox.items(), key=lambda v: v[0][0]):
            side.paste(c, (y * scale, (m.h - 1 - z) * scale, (y + 1) * scale, (m.h - z) * scale))
        for (x, y, z), c in sorted(m.vox.items(), key=lambda v: v[0][2]):
            top.paste(c, (x * scale, y * scale, (x + 1) * scale, (y + 1) * scale))
        views.append((front, side, top))
    width = sum(max(f.width, t.width) + pad for f, s, t in views)
    height = max(f.height for f, s, t in views) + pad + max(s.height for f, s, t in views) + pad + max(t.height for f, s, t in views)
    out = Image.new("RGB", (width, height), (20, 20, 24))
    row2 = max(f.height for f, s, t in views) + pad
    row3 = row2 + max(s.height for f, s, t in views) + pad
    x = 0
    for front, side, top in views:
        out.paste(front, (x, row2 - pad - front.height))
        out.paste(side, (x, row3 - pad - side.height))
        out.paste(top, (x, row3))
        x += max(front.width, top.width) + pad
    out.save(path)


def main():
    parser = argparse.ArgumentParser()
    parser.add_argument("--sheet")
    parser.add_argument("--dry", action="store_true", help="carve and draw the sheet only; write no game file")
    args = parser.parse_args()
    models = {name: make() for name, make in BOTTLES.items()}
    if args.sheet:
        sheet(models, args.sheet)
    if args.dry:
        return
    for name, m in models.items():
        (ROOT / "models" / (name + ".cub")).write_bytes(m.bytes())
    for name, slot in register(list(models)).items():
        print(slot, name, (models[name].w, models[name].d, models[name].h), len(models[name].vox))


if __name__ == "__main__":
    main()
