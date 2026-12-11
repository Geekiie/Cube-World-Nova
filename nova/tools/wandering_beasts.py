"""Sculpt the Crownback shell keep and the articulated Sounding Coil in Alpha voxels."""
from pathlib import Path
from asset_paths import runtime_path
import struct

from grove_models import Cub

STONE = (142, 143, 117)
SHADE = (101, 109, 92)
LICHEN = (126, 149, 89)
TIMBER = (112, 77, 48)
SLATE = (65, 92, 102)
BRASS = (203, 160, 76)
DARK = (39, 49, 48)
TEAL = (47, 105, 104)
BACK = (55, 124, 118)
BELLY = (156, 175, 137)
CREST = (154, 111, 68)
PEARL = (222, 201, 142)


def shell_keep():
    keep = Cub(31, 37, 24)
    for y in range(3, 34):
        half = min(13, 6 + min(y - 3, 33 - y))
        keep.box(15 - half, y, 1, 2 * half + 1, 1, 2, SHADE)
        keep.box(16 - half, y, 3, 2 * half - 1, 1, 1, STONE)
    for x in (4, 22):
        for y in (6, 25):
            keep.cross_section(x, y, 4, 5, 6, 7, STONE)
            keep.box(x + 2, y + 2, 8, 1, 3, 2, DARK)
            keep.cross_section(x - 1, y - 1, 11, 7, 8, 1, SHADE)
            for dx, dy in ((0, 1), (4, 1), (0, 4), (4, 4)):
                keep.box(x + dx, y + dy, 12, 1, 2, 1, LICHEN)
    for x in (6, 24):
        keep.box(x, 12, 4, 2, 13, 2, STONE)
    keep.box(8, 7, 4, 14, 2, 3, STONE)
    for x in (8, 18):
        keep.box(x, 28, 4, 5, 2, 3, STONE)
    keep.box(10, 13, 4, 11, 12, 7, TIMBER)
    for y in (14, 18, 22):
        for x in (10, 20):
            keep.box(x, y, 7, 1, 2, 2, BRASS)
    for step in range(5):
        keep.box(8 + step, 12, 11 + step, 15 - 2 * step, 14, 1, SLATE)
    keep.box(16, 15, 15, 2, 2, 5, SHADE)
    # The watchtower overlooks a lower gatehouse and a roofed wall walk.
    keep.cross_section(22, 25, 12, 5, 6, 4, STONE)
    keep.box(24, 25, 14, 1, 1, 2, DARK)
    keep.cross_section(21, 24, 16, 7, 8, 1, SHADE)
    for dx,dy in ((0,0),(4,0),(0,4),(4,4)):
        keep.box(22+dx,25+dy,17,1,2,2,LICHEN)
    for step in range(3):
        keep.box(4+step,11,8+step,7-2*step,15,1,SLATE)
    keep.box(12, 23, 15, 1, 1, 8, TIMBER)
    keep.box(12, 23, 22, 1, 1, 1, BRASS)
    for x in (8, 21):
        keep.box(x, 10, 0, 2, 17, 1, TIMBER)
    # A bronze bell hangs in the arched southern gate of the shell keep.
    for x in (12,18):
        keep.box(x,28,4,1,2,7,TIMBER)
    keep.box(12,28,10,7,2,1,TIMBER)
    keep.box(15,28,8,1,2,2,BRASS)
    keep.box(14,28,7,3,2,1,BRASS)
    keep.box(13,27,6,5,3,1,BRASS)
    keep.box(15,28,5,1,1,1,DARK)
    return keep


def serpent_head():
    head = Cub(21, 27, 16)
    for y in range(2, 26):
        half = min(7, 3 + y // 2) if y < 15 else max(3, 7 - (y - 15) // 3)
        bottom = 3 if y < 19 else 4
        top = 10 if y < 16 else 8
        for z in range(bottom, top + 1):
            breadth = max(2, half - (1 if z in (bottom, top) else 0))
            color = BELLY if z <= bottom + 1 else BACK if z == top else TEAL
            if y > 18 and z == 6:
                color = DARK
            head.box(10 - breadth, y, z, breadth * 2 + 1, 1, 1, color)
    for side in (-1, 1):
        for t in range(7):
            x = 10 + side * (5 + t // 2)
            head.box(x, 10 - t, 10 + t // 2, 2, 2, 2, PEARL if t > 4 else CREST)
        head.box(10 + side * 7, 14, 8, 1, 3, 2, BRASS)
        head.box(10 + side * 7, 15, 8, 1, 1, 2, DARK)
        head.box(10 + side * 2, 23, 8, 1, 2, 1, DARK)
        for y in (18, 20):
            head.box(10 + side * 5, y, 5, 1, 1, 2, PEARL)
    for y in range(3, 11, 3):
        head.box(9, y, 10, 3, 2, 3, CREST)
    return head


def serpent_link():
    link = Cub(13, 14, 13)
    for y in range(14):
        for z in range(1, 9):
            for x in range(13):
                if ((x - 6) / 5.8)**2 + ((z - 5) / 4.2)**2 > 1:
                    continue
                color = BELLY if z < 4 else TEAL if y % 7 < 2 else BACK
                link.box(x, y, z, 1, 1, 1, color)
    for t in range(4):
        link.box(5, 4 + t, 8 + t, 3, 5 - t, 1, CREST if t < 3 else PEARL)
    return link


def serpent_fluke():
    fluke = Cub(21, 13, 5)
    for x in range(21):
        span = abs(x - 10)
        y = 2 + (10 - span) // 2
        length = min(6, span + 2)
        fluke.box(x, y, 2 - span // 7, 1, length, 1, TEAL if span > 1 else BELLY)
        if span < 8:
            fluke.box(x, y + 1, 3 - span // 7, 1, length - 1, 1, BACK)
    return fluke


def generate(directory):
    directory.mkdir(exist_ok=True, parents=True)
    for name, make in (("crownback-keep", shell_keep), ("coil-head", serpent_head),
                       ("coil-link", serpent_link), ("coil-fluke", serpent_fluke)):
        mesh = make()
        (directory / ("zzzzzz-" + name + ".cub")).write_bytes(
            struct.pack("<iii", mesh.w, mesh.d, mesh.h) + mesh.pixels)


if __name__ == "__main__":
    generate(runtime_path("zz-nova-fieldcraft") / "models")
