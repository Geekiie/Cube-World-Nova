"""Build the Stillwater Reach rope punt in Alpha's RGB voxel format."""
import argparse
from pathlib import Path
import struct

from asset_paths import runtime_path
from grove_models import Cub


NAME = "zzzzzzzzzzzzzzzzzzzzzzz-stillwater-haul.cub"
PITCH = (68, 58, 52)
EARTH = (99, 70, 54)
IRON = (68, 81, 77)
BRONZE = (172, 123, 70)
HEMP = (158, 129, 84)
BOARDS = [(134, 96, 65), (153, 113, 75), (144, 104, 69), (126, 89, 63)]


def build():
    boat = Cub(13, 7, 7)
    # Double-ended work scow. Rounded lower strakes step out toward both docks.
    boat.box(3, 2, 0, 7, 3, 1, PITCH)
    for x in range(1, 12):
        beam = 1 if x in (1, 11) else 2
        boat.box(x, 3-beam, 1, 1, beam*2+1, 1, EARTH)
    for x in range(13):
        beam = 2 if x in (0, 12) else 3
        boat.box(x, 3-beam, 2, 1, 2*beam+1, 1, IRON if x in (2, 10) else EARTH)
        for y in range(3-beam, 4+beam):
            board = BOARDS[(x + (y//3 if x%5 == 1 else 0)) % len(BOARDS)]
            boat.box(x, y, 3, 1, 1, 1, board)
    # Railed sides and two open, five-plank-wide transverse boarding faces.
    for y in (0, 6):
        for x in (2, 6, 10):
            boat.box(x, y, 4, 1, 1, 2, BRONZE if x == 6 else EARTH)
        boat.box(2, y, 5, 9, 1, 1, HEMP)
    # Mooring windlass on the port side. Its ratchet and hood remain out of the aisle.
    boat.box(3, 0, 4, 3, 1, 1, IRON)
    boat.box(3, 1, 4, 1, 1, 1, BRONZE)
    boat.box(4, 1, 4, 1, 1, 1, HEMP)
    boat.box(5, 1, 4, 1, 1, 1, BRONZE)
    boat.box(8, 6, 4, 1, 1, 1, IRON)
    boat.box(8, 6, 5, 1, 1, 1, (246, 195, 108))
    boat.box(8, 6, 6, 1, 1, 1, BRONZE)
    return struct.pack("<3i", boat.w, boat.d, boat.h) + boat.pixels


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--output", type=Path, default=runtime_path("zz-nova-fieldcraft") / "models")
    parser.add_argument("--check", action="store_true")
    args = parser.parse_args()
    target = args.output / NAME
    if args.check:
        if target.read_bytes() != build():
            raise SystemExit("The installed punt differs from its model source")
    else:
        args.output.mkdir(parents=True, exist_ok=True)
        target.write_bytes(build())
