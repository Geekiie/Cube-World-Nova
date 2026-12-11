"""Rebuild the native brass-and-horn Archive lantern held in the Alpha lamp socket."""
from pathlib import Path
import struct

root = Path(__file__).resolve().parents[1]
folder = (root / "additions" if (root / "additions").is_dir() else root / "recipe" / "mods")
dest = folder / "zz-nova-fieldcraft" / "models" / "zzzzzz-ash-lantern.cub"
size = (11, 9, 16)
dark, brass, rim = (74, 62, 55), (151, 116, 75), (189, 153, 100)
glass, wick = (216, 165, 97), (243, 201, 128)

def color(x, y, z):
    a, b = abs(x), abs(y)
    if z <= 1 and a <= 3 and b <= 2 and a+b <= 4:
        return dark if z == 0 else rim
    if z in (2, 9) and a <= 4 and b <= 3 and a+b <= 6:
        return brass if z == 2 else rim
    if 3 <= z <= 8 and a <= 3 and b <= 2:
        if a == 3 and b == 2:
            return brass
        if ((x + y + z) % 8 == 0 and (a == 3 or b == 2)):
            return rim
        return wick if z <= 6 and a+b <= 3 else glass
    if z in (10, 11) and a <= 3-(z-10) and b <= 2 and a+b <= 4:
        return dark if z == 10 else brass
    if b == 0 and ((12 <= z <= 14 and a == 2) or (z == 15 and a <= 1)):
        return rim
    if x == -4 and y == -1 and 4 <= z <= 7:
        return (163, 135, 99) if z > 4 else dark
    return (0, 0, 0)

voxels=bytearray()
for z in range(size[2]):
    for y in range(size[1]):
        for x in range(size[0]):
            voxels.extend(color(x-size[0]//2,y-size[1]//2,z))
dest.parent.mkdir(parents=True,exist_ok=True)
dest.write_bytes(struct.pack("<3i",*size)+voxels)
