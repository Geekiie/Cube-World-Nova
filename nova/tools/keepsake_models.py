"""Own models for three Nova keepsakes that borrowed other art until 2.2.5.

- Traveler's Oath (legacy::OathItem): a folded parchment, tied with cord and sealed in red wax.
  Was Alpha's quest-item-amulet01.
- Trail Ribbon (legacy::Ribbon): a faded ribbon loosely looped (level 1), or the same ribbon tied
  in a bright knot round a small wooden trail tag (level 2+). Was quest-item-amulet02.
- Spectral Koi (Lantern catch landed on a Veil night): the koi's own catch silhouette, pale and
  blue-white, with a glowing eye, a longer veil of fins and a trailing ghost tail. Was the plain
  koi catch.

Written into additions/zz-nova-fieldcraft/models; each file has a model-slots.tsv row.
Alpha item style: a handful of flat tones, one light step per two layers, canvas cropped close.
"""
import struct
import sys
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]
OUT = ROOT / "additions" / "zz-nova-fieldcraft" / "models"
PREFIX = "z" * 12 + "-keepsake-"
FILES = (PREFIX + "oath.cub", PREFIX + "ribbon-faded.cub", PREFIX + "ribbon-tied.cub", PREFIX + "spectral-koi.cub")


def write(name, dims, vox, out):
    w, d, h = dims
    data = bytearray(w * d * h * 3)
    bands = max(1, (h + 1) // 2)
    for (x, y, z), c in vox.items():
        assert 0 <= x < w and 0 <= y < d and 0 <= z < h, (name, x, y, z)
        f = .9 + .14 * (z // 2) / max(1, bands - 1)
        i = 3 * ((z * d + y) * w + x)
        data[i:i + 3] = bytes(max(8, min(255, round(q * f))) for q in c)
    (out / name).write_bytes(struct.pack("<3i", w, d, h) + data)


def box(v, x0, y0, z0, x1, y1, z1, c):
    for z in range(z0, z1 + 1):
        for y in range(y0, y1 + 1):
            for x in range(x0, x1 + 1):
                v[x, y, z] = c


PAPER, PAPER_D, CORD, WAX, WAX_L, INK = (246, 232, 196), (214, 192, 146), (150, 96, 50), (200, 20, 30), (255, 80, 80), (70, 50, 40)


def oath():
    v = {}
    # a folded sheet: two leaves, the upper one a little shorter, lying flat
    box(v, 0, 0, 0, 9, 7, 0, PAPER_D)
    box(v, 0, 0, 1, 9, 6, 1, PAPER)
    for x in (2, 4, 6):
        v[x, 2, 1] = INK
        v[x + 1, 4, 1] = INK
    # cord across the middle
    for y in range(0, 8):
        v[5, y, 2 if y < 7 else 1] = CORD
    # red wax seal pressed over the cord
    box(v, 4, 2, 2, 6, 4, 2, WAX)
    v[5, 3, 3] = WAX_L
    v[4, 3, 3] = WAX
    v[6, 3, 3] = WAX
    v[5, 2, 3] = WAX
    v[5, 4, 3] = WAX
    return (10, 8, 4), v


def ribbon(tied):
    v = {}
    main = (226, 40, 60) if tied else (200, 150, 150)
    dark = (160, 20, 40) if tied else (160, 120, 124)
    if tied:
        # small wooden trail tag the ribbon is knotted round
        box(v, 2, 1, 0, 6, 5, 1, (150, 100, 56))
        box(v, 3, 2, 2, 5, 4, 2, (120, 78, 40))
        v[4, 3, 2] = (90, 56, 30)
    # loop: a ring of ribbon standing upright
    for x, z in ((3, 3), (2, 4), (2, 5), (3, 6), (4, 6), (5, 6), (6, 5), (6, 4), (5, 3)):
        v[x, 3, z] = main
        v[x, 2, z] = dark
    # knot and two tails, the faded one loose and longer
    box(v, 4, 2, 2 if tied else 1, 4, 3, 3, dark)
    tails = ((3, 4, 1), (2, 5, 0), (1, 6, 0)) if tied else ((3, 4, 0), (2, 5, 0), (1, 6, 0), (0, 7, 0))
    for x, y, z in tails:
        v[x, y, z] = main
        v[8 - x, y, z] = main
    return (9, 8, 7), v


def spectral_koi(koi):
    """Recolour and extend the koi catch: blue-white ghost body, glowing eye, veil fins."""
    w, d, h = struct.unpack_from("<3i", koi)
    src = {}
    for i, rgb in enumerate(struct.iter_unpack("3B", koi[12:12 + 3 * w * d * h])):
        if any(rgb):
            src[i % w, i // w % d, i // (w * d)] = rgb
    grow_y, grow_z = 4, 2
    v = {}
    for (x, y, z), (r, g, b) in src.items():
        lum = (r * .3 + g * .59 + b * .11) / 255
        if lum < .3:
            c = (120, 255, 255)  # the eye glows
        elif r > g + 60:
            c = (150, 170, 255)  # the koi's red patches become a pale violet-blue
        else:
            t = min(1, max(0, (lum - .4) / .55))
            c = tuple(round(a + (bb - a) * t) for a, bb in zip((110, 170, 230), (236, 250, 255)))
        v[x, y + grow_y, z] = c
    ys = [p[1] for p in v]
    tail = min(ys)
    # the ghost tail: the rearmost slice trails back in a forked, thinning veil
    rear = [(x, z) for (x, y, z) in v if y == tail]
    cx = sum(x for x, _ in rear) / len(rear)
    for step in range(1, grow_y + 1):
        for x, z in rear:
            spread = 1 if x >= cx else -1
            nx = x + (spread if step >= 2 else 0)
            if (step + x + z) % 2 == 0 and 0 <= nx < w:
                v[nx, tail - step, z] = (170, 220, 255) if step < 3 else (210, 240, 255)
    # the dorsal fin rises into a taller veil
    top = max(p[2] for p in v)
    for (x, y, z) in list(v):
        if z == top and abs(x - cx) <= 1 and y % 2 == 0:
            v[x, y, z + 1] = (200, 236, 255)
            if y % 4 == 0:
                v[x, y, z + 2] = (230, 248, 255)
    return (w, d + grow_y, h + grow_z), v


def generate(out=OUT):
    out.mkdir(parents=True, exist_ok=True)
    write(FILES[0], *oath(), out)
    write(FILES[1], *ribbon(False), out)
    write(FILES[2], *ribbon(True), out)
    koi = (ROOT / "additions" / "zz-nova-fieldcraft" / "models" / ("z" * 10 + "-angling-koi-catch.cub")).read_bytes()
    write(FILES[3], *spectral_koi(koi), out)


if __name__ == "__main__":
    generate(Path(sys.argv[1]) if len(sys.argv) > 1 else OUT)
