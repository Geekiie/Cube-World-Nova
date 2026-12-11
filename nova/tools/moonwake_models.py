"""Model the Moonwake Whale's body, flukes and left and right pectoral fins."""
from pathlib import Path
from asset_paths import runtime_path
from math import sqrt
import struct

from grove_models import Cub


BACK = (83, 115, 131)
FLANK = (109, 146, 153)
BELLY = (186, 199, 185)
PLEAT = (147, 174, 168)
INK = (34, 53, 64)


def body():
    m = Cub(20, 44, 16)
    # Each transverse station is a tail-to-nose slice with its own half-width,
    # keel and back height. A long taper leads into the stalk of the flukes.
    stations = [(0, 2, 6, 9), (5, 3, 5, 10), (12, 6, 3, 12),
                (22, 9, 1, 14), (30, 10, 1, 14), (36, 9, 2, 12),
                (40, 7, 3, 10), (43, 4, 4, 8)]
    for start, end in zip(stations, stations[1:]):
        for y in range(start[0], end[0] + 1):
            t = (y - start[0]) / (end[0] - start[0])
            width, floor, roof = (round(a + t * (b-a)) for a, b in zip(start[1:], end[1:]))
            for z in range(floor, roof + 1):
                h = (2*z - roof - floor) / (roof - floor + 1)
                half = max(1, round(width * sqrt(1 - h*h)))
                for x in range(10-half, 10+half):
                    if h < -.29:
                        c = PLEAT if y > 22 and (abs(x-9.5) + (43-y)//5) % 4 == 1.5 else BELLY
                    elif h < .14:
                        c = FLANK
                    else:
                        c = BACK
                    m.box(x, y, z, 1, 1, 1, c)
    # Forward-set eyes and pale scuffs follow the outer skin on each flank.
    for mirror in (False, True):
        for y, z, color in ((33, 8, INK), (34, 8, INK), (34, 9, (207,225,209)),
                            (27, 8, PLEAT), (26, 8, PLEAT), (24, 9, PLEAT)):
            for side in range(10):
                x = 19-side if mirror else side
                at = 3*(x + m.w*(y + m.d*z))
                if any(m.pixels[at:at+3]):
                    m.box(x, y, z, 1, 1, 1, color)
                    break
    m.box(8, 29, 14, 1, 2, 1, INK)
    m.box(11, 29, 14, 1, 2, 1, INK)
    m.box(9, 15, 12, 2, 4, 3, BACK)
    m.box(9, 14, 14, 2, 2, 2, BACK)
    return m


def flukes():
    m = Cub(26, 18, 6)
    for y in range(3, 18):
        half = 2 if y < 11 else 3
        m.box(13-half, y, 2, half*2, 1, 3, BACK)
        m.box(14-half, y, 1, half*2-2, 1, 1, PLEAT)
    for x in range(26):
        span = int(abs(x - 12.5))
        fore = 9 - span//3
        aft = max(0, 4-span//2) if span <= 8 else span-8
        m.box(x, aft, 2, 1, fore-aft+1, 1, FLANK)
        if span < 11:
            m.box(x, aft+1, 3, 1, fore-aft, 1, BACK)
    return m


def pectoral(port):
    m = Cub(14, 12, 6)
    for i in range(14):
        x = 13-i if port else i
        aft = max(0, 5-i//2)
        fore = 11-i//2 if i < 9 else 7-(i-8)
        z = 4-i//4
        m.box(x, aft, z, 1, fore-aft+1, 1, FLANK)
        if fore > aft+1:
            m.box(x, aft+1, z-1, 1, fore-aft-1, 1, BELLY)
        if i < 8:
            m.box(x, aft+1, z+1, 1, fore-aft-1, 1, BACK)
    return m


def generate(directory):
    directory.mkdir(parents=True, exist_ok=True)
    for name, piece in (("body", body()), ("flukes", flukes()), ("port", pectoral(True)),
                        ("starboard", pectoral(False))):
        raw = struct.pack("<iii", piece.w, piece.d, piece.h) + piece.pixels
        (directory / ("zzz-moonwake-" + name + ".cub")).write_bytes(raw)


if __name__ == "__main__":
    generate(runtime_path("wollay-quests") / "models")
