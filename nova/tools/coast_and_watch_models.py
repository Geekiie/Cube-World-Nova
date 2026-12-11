"""Carve the dispatch kit, cargo, signal relay and stone sun from the archive scenes."""
import argparse
import struct
from pathlib import Path

from asset_paths import runtime_path
from grove_models import Cub

PREFIX = "z" * 109 + "-coast-and-watch-"
OAK, END, GRAIN = (124, 78, 49), (158, 110, 69), (78, 51, 40)
ROPE, CANVAS, PAPER = (180, 149, 94), (203, 183, 142), (222, 207, 161)
IRON, EDGE, BRASS = (52, 59, 68), (101, 109, 110), (185, 140, 67)
RED, HOT, ASH = (161, 55, 51), (244, 133, 57), (66, 65, 72)


def freight(opened):
    c = Cub(17, 14, 15)
    c.cross_section(0, 1, 0, 17, 12, 2, GRAIN)
    c.box(1, 2, 2, 15, 10, 7, OAK)
    for y in (1, 12):
        for z in (2, 5, 8):
            c.box(0, y, z, 17, 1, 2, END if z == 5 else OAK)
        c.box(2, y, 3, 1, 1, 1, EDGE)
        c.box(14, y, 8, 1, 1, 1, EDGE)
    for x in (3, 13):
        c.box(x, 0, 1, 1, 14, 1, ROPE)
        for y in (0, 13):
            c.box(x, y, 2, 1, 1, 8, ROPE)
    if opened:
        c.box(1, 1, 9, 15, 2, 5, END)
        c.box(2, 2, 9, 13, 1, 3, GRAIN)
        c.cross_section(1, 5, 9, 9, 7, 3, CANVAS)
        c.box(5, 5, 12, 1, 6, 1, ROPE)
        c.cross_section(10, 6, 9, 5, 5, 2, PAPER)
        c.box(11, 8, 11, 3, 2, 1, RED)
    else:
        c.cross_section(0, 1, 9, 17, 12, 2, END)
        for x in (3, 13):
            c.box(x, 1, 11, 1, 12, 1, ROPE)
        c.box(1, 6, 11, 15, 1, 1, ROPE)
        c.box(7, 11, 7, 4, 3, 4, IRON)
        c.box(8, 13, 8, 2, 1, 2, BRASS)
    return c


def relay(raised):
    c = Cub(13, 12, 20)
    c.cross_section(0, 0, 0, 13, 12, 2, IRON)
    c.cross_section(2, 2, 2, 9, 8, 3, EDGE)
    c.cross_section(3, 3, 5, 7, 6, 5, IRON)
    for x in (3, 9):
        c.box(x, 3, 9, 1, 6, 5, BRASS)
    c.box(4, 4, 9, 5, 4, 5, HOT if raised else (113, 56, 44))
    c.box(4, 3, 13, 5, 1, 1, EDGE)
    c.cross_section(2, 2, 14, 9, 8, 2, IRON)
    c.box(6, 4, 16, 1, 2, 3, BRASS)
    for i in range(4):
        c.box(7 + i, 4, (18 - i if not raised else 18), 2, 2, 1, RED)
    c.box(4, 10, 4, 5, 1, 3, BRASS)
    c.box(6, 11, 5, 1, 1, 1, IRON)
    return c


def seal(active):
    c = Cub(17, 15, 14)
    c.cross_section(0, 0, 0, 17, 15, 2, ASH)
    c.cross_section(1, 1, 2, 15, 13, 2, (126, 127, 109))
    c.cross_section(3, 4, 4, 11, 7, 2, (149, 140, 108))
    gold = (246, 202, 92) if active else (136, 109, 73)
    for x in range(2, 15):
        for z in range(3, 14):
            u, v = x - 8, z - 8
            spoke = (u == 0 or v == 0 or abs(u) == abs(v))
            if u*u+v*v <= 16 or spoke and u*u+v*v <= 29:
                c.box(x, 6, z, 1, 3, 1, gold if spoke else BRASS)
    c.cross_section(6, 5, 7, 5, 5, 3, (253, 230, 147) if active else (165, 139, 88))
    return c


def dispatch(coat_path):
    raw = coat_path.read_bytes()
    w, d, h = struct.unpack("<iii", raw[:12])
    c = Cub(w + 2, d + 4, h)
    for z in range(h):
        for y in range(d):
            for x in range(w):
                i = 12 + 3*(x + w*(y+d*z))
                rgb = raw[i:i+3]
                if any(rgb):
                    c.box(x+1, y+2, z, 1, 1, 1, rgb)
    for z in range(2, h):
        x = 2+(z-2)*(w-4)//(h-3)
        c.box(x, d+1, z, 2, 2, 1, GRAIN)
        c.box(x, 1, z, 2, 2, 1, GRAIN)
    c.cross_section(0, d-1, 1, 6, 5, 4, OAK)
    c.box(1, d+2, 3, 4, 1, 1, RED)
    c.box(2, d+3, 2, 2, 1, 1, BRASS)
    c.box(1, d, 5, 4, 2, 1, PAPER)
    return c


def main():
    p = argparse.ArgumentParser(description=__doc__)
    p.add_argument("--output", type=Path, default=runtime_path("zz-nova-fieldcraft") / "models")
    p.add_argument("--coat", type=Path, default=runtime_path("wollay-quests")/"models"/"zz-travel-coat.cub")
    a = p.parse_args()
    a.output.mkdir(parents=True, exist_ok=True)
    models = {"sealed-freight": freight(False), "opened-freight": freight(True),
              "signal-housing": relay(False), "signal-raised": relay(True),
              "sleeping-sun": seal(False), "waking-sun": seal(True), "dispatch-coat": dispatch(a.coat)}
    for name, model in models.items():
        model.save(a.output, name, PREFIX)


if __name__ == "__main__":
    main()
