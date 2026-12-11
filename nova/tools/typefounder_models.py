"""Build the Archive's bronze casting and its interlocking chain eye."""
import argparse
import struct
from pathlib import Path

from grove_models import Cub
from asset_paths import runtime_path

PREFIX = "zzzzzzzzzzzzzzzzzzzzzzzzzzzzzzzz-typefounders-"
IRON = (58, 54, 57)
STEEL = (94, 87, 86)
RIM = (143, 122, 100)
BRONZE = (166, 112, 70)
GILT = (213, 161, 92)
HEAT = (245, 180, 93)


def casting():
    m = Cub(13, 11, 10)
    # A shoe heel, a widening skirt and two copper retaining hoops.
    m.box(2, 2, 0, 9, 7, 1, IRON)
    for z in range(1, 7):
        inset = 1 if z == 1 or z == 6 else 0
        c = BRONZE if z in (2, 5) else STEEL if z in (1, 6) else IRON
        m.box(inset, 2, z, 13 - inset*2, 7, 1, c)
        m.box(2, inset, z, 9, 11 - inset*2, 1, c)
    # The stamp on each long face is an E. Its warming inset faces the galleries.
    for y in (0, 10):
        for x,z in [(5,3),(5,4),(5,5),(6,3),(7,3),(6,4),(6,5),(7,5)]:
            m.box(x, y, z, 1, 1, 1, GILT)
        for x in (3, 9):
            m.box(x, y, 4, 1, 1, 1, HEAT)
    m.box(2, 2, 7, 9, 7, 1, RIM)
    m.box(4, 3, 8, 5, 5, 1, IRON)
    m.box(5, 4, 9, 3, 3, 1, BRONZE)
    return m


def chain():
    m = Cub(5, 3, 7)
    m.box(1, 1, 0, 3, 1, 1, RIM)
    m.box(0, 1, 1, 1, 1, 5, STEEL)
    m.box(4, 1, 1, 1, 1, 5, IRON)
    m.box(1, 1, 6, 3, 1, 1, RIM)
    return m


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--output", type=Path, default=runtime_path("zz-nova-fieldcraft") / "models")
    parser.add_argument("--check", action="store_true")
    args = parser.parse_args()
    for name, m in [("casting", casting()), ("chain", chain())]:
        file = args.output/(PREFIX + name + ".cub")
        raw = struct.pack("<3i", m.w, m.d, m.h) + m.pixels
        if args.check:
            if file.read_bytes() != raw:
                raise SystemExit(f"Unexpected Archive model at {file}")
        else:
            args.output.mkdir(parents=True, exist_ok=True)
            file.write_bytes(raw)
