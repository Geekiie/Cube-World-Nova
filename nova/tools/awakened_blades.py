"""Build two spirit weapons on the Alpha greatsword's 3 by 13 by 37 voxel grip."""
import argparse
from pathlib import Path
import struct


def blade(night):
    width, depth, height = 3, 13, 37
    pixels = bytearray(width * depth * height * 3)
    edge, steel, glint = ((151, 203, 218), (60, 82, 122), (209, 217, 246)) if night else (
        (220, 178, 93), (124, 98, 79), (250, 220, 143))
    leather, wrap = (69, 59, 66), (103, 80, 73)

    def put(x, y, z, color):
        if 0 <= x < width and 0 <= y < depth and 0 <= z < height:
            offset = 3 * (x + width * (y + depth * z))
            pixels[offset:offset + 3] = bytes(color)

    for z in range(height):
        if z < 8:
            for x, y in ((0, 6), (2, 6), (1, 5), (1, 6), (1, 7)):
                put(x, y, z, edge if z in (0, 7) else wrap if z % 2 else leather)
        elif z <= 10:
            for dy in range(-6, 7):
                curl = abs(dy) // 3
                if abs(z - 8 - curl) <= 1:
                    for x in range(3):
                        put(x, 6 + dy, z, edge if x != 1 else steel)
        else:
            # Nightskein's blade sweeps toward a single edge. Dawncleft's
            # divided ridge lets light through the base of the fuller.
            centre = 6 + ((z-12)//9 if night else 0)
            radius = min(4, max(0, (37-z)//2), 2+(z-10)//4)
            for dy in range(-radius, radius+1):
                if not night and dy == 0 and 15 <= z <= 21:
                    continue
                put(1, centre+dy, z, edge if abs(dy) == radius else steel)
                if dy == (-1 if night else 1) and z % 8 < 5:
                    put(0, centre+dy, z, glint)
                    put(2, centre+dy, z, glint)
    return struct.pack("<iii", width, depth, height) + pixels


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("out", type=Path)
    args = parser.parse_args()
    args.out.mkdir(parents=True, exist_ok=True)
    for stem, night in (("dawncleft", False), ("nightskein", True)):
        (args.out / ("zzzzzz-" + stem + ".cub")).write_bytes(blade(night))
