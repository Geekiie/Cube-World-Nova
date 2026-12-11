"""2.2.39: the twelve gate relics of the four old peoples (AncientLayers.inl relicModel).

Small hand-sized Alpha-scale pieces in each people's own stone and metal colours
(WollayOldVoices.cpp palette): the relay builders' verdigris and brass, the caern
bearers' bone and ochre, the meridian astronomers' pale star metal and sky glass,
and the sealwrights' iron, copper and ember.
"""
import argparse
import math
import struct
from pathlib import Path
from asset_paths import runtime_path
from grove_models import Cub

# Relay builders.
SLATE, VERDIGRIS, BRASS, CONDUIT = (50, 76, 81), (109, 136, 129), (173, 147, 78), (112, 207, 172)
BRIGHT_BRASS = (214, 180, 98)
# Caern bearers.
BONE, BONE_SHADE, OCHRE, CAERN, FLOOD = (222, 214, 190), (186, 176, 150), (176, 135, 93), (120, 103, 87), (88, 132, 150)
# Meridian astronomers.
STAR, STAR_SHADE, GILT, SKY, SKY_DEEP = (193, 203, 196), (130, 154, 162), (216, 189, 129), (165, 218, 226), (96, 160, 182)
# Sealwrights.
IRON, IRON_EDGE, COPPER, EMBER, CLAY = (72, 68, 66), (112, 106, 101), (174, 125, 66), (227, 157, 72), (124, 83, 60)


def disc(m, cx, cz, y, depth, r_out, r_in, color, pick=None):
    for x in range(m.w):
        for z in range(m.h):
            d = math.hypot(x - cx, z - cz)
            if r_in <= d <= r_out and (pick is None or pick(x, z, d)):
                m.box(x, y, z, 1, depth, 1, color)


def mainspring():
    m = Cub(13, 3, 13)
    # A flat brass coil wound in on itself, with the outer end bent into a hook.
    for t in range(0, 900):
        a = t / 40.0
        r = 1.2 + a * 0.62
        if r > 5.6:
            break
        x, z = int(round(6 + math.cos(a) * r)), int(round(6 + math.sin(a) * r))
        m.box(x, 0, z, 1, 3, 1, BRASS if t % 9 else BRIGHT_BRASS)
    m.box(5, 0, 5, 3, 3, 3, VERDIGRIS)
    m.box(6, 0, 6, 1, 3, 1, SLATE)
    m.box(11, 0, 9, 1, 3, 3, BRIGHT_BRASS)
    return m


def governor():
    m = Cub(13, 5, 14)
    m.box(6, 1, 0, 1, 3, 13, VERDIGRIS)            # the spindle
    disc(m, 6, 4, 1, 3, 5.4, 4.3, BRASS)            # the toothed wheel at its foot
    disc(m, 6, 4, 1, 3, 6.2, 5.4, BRIGHT_BRASS, lambda x, z, d: (x + z) % 2 == 0)
    for x, z in ((3, 11), (9, 11)):                 # two weights swung out on arms
        m.box(x, 1, z, 2, 3, 2, BRASS)
        m.box(x + (1 if x < 6 else -1), 2, z - 1, 1, 1, 1, VERDIGRIS)
    m.box(4, 2, 12, 5, 1, 1, VERDIGRIS)
    m.box(5, 1, 13, 3, 3, 1, BRIGHT_BRASS)
    return m


def signal_lens():
    m = Cub(13, 4, 13)
    disc(m, 6, 6, 0, 4, 6.2, 4.6, BRASS)
    disc(m, 6, 6, 1, 2, 4.6, 0, CONDUIT)
    disc(m, 6, 6, 0, 1, 2.0, 0, (178, 236, 210))
    m.box(5, 0, 0, 3, 4, 1, VERDIGRIS)
    m.box(8, 0, 8, 2, 1, 2, (200, 245, 226))
    return m


def knucklebone():
    m = Cub(14, 6, 8)
    m.box(3, 1, 2, 8, 4, 4, BONE)                   # the shaft
    m.box(3, 1, 2, 8, 1, 1, BONE_SHADE)
    for x in (0, 10):                               # the two worn knuckles
        m.box(x, 0, 1, 4, 6, 6, BONE)
        m.box(x + 1, 0, 0, 2, 6, 8, BONE)
        m.box(x, 0, 1, 4, 1, 2, BONE_SHADE)
    m.box(6, 1, 6, 2, 3, 1, OCHRE)                  # an ochre counting band
    return m


def flood_tally():
    m = Cub(9, 4, 15)
    m.box(0, 0, 0, 9, 4, 15, CAERN)
    m.box(1, 0, 14, 7, 4, 1, (138, 120, 102))
    for z in range(2, 13, 2):                       # the tally notches
        m.box(0, 0, z, 3 + (z // 2) % 3, 1, 1, (78, 66, 58))
    for x in range(9):                              # the high-water line
        m.box(x, 0, 9 + (x % 3 == 1), 1, 1, 1, FLOOD)
    m.box(6, 0, 3, 2, 1, 2, OCHRE)
    return m


def ring_shard():
    m = Cub(15, 4, 10)
    disc(m, 7, -4, 0, 4, 13.2, 10.2, OCHRE, lambda x, z, d: z >= 0)
    disc(m, 7, -4, 0, 1, 12.0, 11.0, (224, 177, 101), lambda x, z, d: z >= 0)
    m.box(0, 0, 0, 2, 4, 2, (150, 118, 84))         # the broken ends
    m.box(13, 0, 0, 2, 4, 2, (150, 118, 84))
    return m


def star_shard():
    m = Cub(9, 6, 15)
    for z, (x, w) in enumerate(((3, 3), (2, 5), (2, 5), (1, 6), (1, 7), (2, 6), (2, 6), (3, 5),
                                (3, 4), (3, 4), (4, 3), (4, 3), (4, 2), (5, 1), (5, 1))):
        m.box(x, 1, z, w, 4, 1, STAR if z % 4 else STAR_SHADE)
        m.box(x, 0, z, 1, 1, 1, SKY)
    m.box(4, 0, 4, 1, 1, 6, (222, 244, 246))        # a bright seam
    m.box(2, 1, 0, 5, 4, 1, GILT)
    return m


def astrolabe():
    m = Cub(15, 3, 15)
    disc(m, 7, 7, 0, 3, 7.2, 6.0, GILT)
    disc(m, 7, 7, 1, 1, 6.0, 0, (180, 160, 110))
    disc(m, 7, 7, 0, 1, 4.2, 3.4, STAR_SHADE)
    for a in range(12):                             # a notch for every star, one left empty
        if a == 7:
            continue
        x, z = int(round(7 + math.cos(a * math.pi / 6) * 5.2)), int(round(7 + math.sin(a * math.pi / 6) * 5.2))
        m.box(x, 0, z, 1, 1, 1, SKY)
    for i in range(-5, 6):                          # the alidade
        m.box(7 + i, 0, 7 + i // 2, 1, 1, 1, STAR)
    m.box(6, 0, 14, 3, 3, 1, GILT)
    return m


def sky_eye():
    m = Cub(11, 9, 12)
    for x in range(11):
        for y in range(9):
            for z in range(1, 11):
                d = math.sqrt((x - 5) ** 2 + ((y - 4) * 1.15) ** 2 + (z - 5.5) ** 2)
                if d <= 4.4:
                    m.box(x, y, z, 1, 1, 1, SKY if d > 2.2 else (214, 246, 250))
    m.box(4, 0, 4, 3, 1, 3, SKY_DEEP)               # the pupil
    m.box(5, 0, 5, 1, 1, 1, (40, 70, 92))
    m.box(2, 1, 0, 7, 7, 2, STAR_SHADE)             # its star-metal setting
    m.box(3, 2, 0, 5, 5, 1, GILT)
    return m


def punch():
    m = Cub(5, 5, 16)
    m.box(1, 1, 3, 3, 3, 12, IRON)
    m.box(1, 1, 3, 1, 3, 12, IRON_EDGE)
    m.box(0, 0, 13, 5, 5, 3, IRON)                  # the struck head
    m.box(0, 0, 15, 5, 5, 1, IRON_EDGE)
    m.box(1, 1, 8, 3, 3, 2, COPPER)                 # a copper grip band
    m.box(2, 2, 0, 1, 1, 3, IRON_EDGE)              # the point
    m.box(1, 1, 2, 3, 3, 1, IRON)
    return m


def ember():
    m = Cub(11, 11, 11)
    for z, r in enumerate((3, 4, 5, 5, 5, 5, 4, 4, 3)):
        for x in range(11):
            for y in range(11):
                if math.hypot(x - 5, y - 5) <= r:
                    m.box(x, y, z, 1, 1, 1, CLAY if (z + x) % 5 else (106, 70, 52))
    for x in range(11):                             # the glowing coal in its mouth
        for y in range(11):
            d = math.hypot(x - 5, y - 5)
            if d <= 2.6:
                m.box(x, y, 9, 1, 1, 1, EMBER if d > 1.2 else (252, 214, 120))
    m.box(4, 4, 10, 3, 3, 1, EMBER)
    m.box(0, 4, 4, 11, 3, 1, COPPER)                # a copper band round the pot
    return m


def deep_key():
    m = Cub(7, 3, 18)
    disc(m, 3, 14, 0, 3, 3.4, 1.6, IRON)            # the bow
    m.box(2, 0, 13, 3, 1, 3, COPPER)
    m.box(3, 0, 2, 1, 3, 10, IRON)                  # the shank
    m.box(3, 0, 2, 1, 1, 10, IRON_EDGE)
    m.box(4, 0, 1, 3, 3, 2, IRON)                   # the heavy bit
    m.box(4, 0, 4, 2, 3, 2, IRON)
    m.box(5, 0, 1, 1, 1, 1, (40, 38, 37))
    return m


MODELS = {
    "mainspring": mainspring, "governor": governor, "signal-lens": signal_lens,
    "knucklebone": knucklebone, "flood-tally": flood_tally, "ring-shard": ring_shard,
    "star-shard": star_shard, "astrolabe": astrolabe, "sky-eye": sky_eye,
    "punch": punch, "ember": ember, "deep-key": deep_key,
}


if __name__ == "__main__":
    parser = argparse.ArgumentParser()
    parser.add_argument("--out", type=Path, default=runtime_path("zz-nova-fieldcraft") / "models")
    destination = parser.parse_args().out
    destination.mkdir(parents=True, exist_ok=True)
    for name, build in MODELS.items():
        m = build()
        (destination / ("zzzzzzzzzz-ancient-" + name + ".cub")).write_bytes(struct.pack("<3I", m.w, m.d, m.h) + m.pixels)
        print(name, m.w, m.d, m.h)
