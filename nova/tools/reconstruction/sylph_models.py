"""Generate the original Sylph faces, hands and paired leaf-wing voxel mesh."""
from pathlib import Path
import struct

destination = Path(__file__).resolve().parents[1] / "mods/wollay-combat/models"
destination.mkdir(parents=True, exist_ok=True)


def save(name, size, shape):
    nx, ny, nz = size
    voxels = bytearray()
    for z in range(nz):
        for y in range(ny):
            for x in range(nx):
                voxels.extend(shape(x, y, z) or (0, 0, 0))
    (destination / (name + ".cub")).write_bytes(struct.pack("<iii", *size) + voxels)


tones = ((139, 202, 174), (128, 188, 201), (167, 181, 206))
markings = ((235, 229, 146), (121, 240, 229), (245, 182, 217))
for gender in ("m", "f"):
    for variant, skin in enumerate(tones):
        def head(x, y, z):
            # The leafy ears sweep back from the temples, exposing the tips beyond hair.
            if x in (0, 10) and 2 <= y <= 4 and 5 <= z <= 6:
                return markings[variant]
            if x in (1, 9) and 2 <= y <= 5 and 4 <= z <= 6:
                return skin
            if not (2 <= x <= 8 and 1 <= y <= 6 and z <= 7):
                return
            if z == 0 and (x in (2, 8) or y in (1, 6)):
                return
            if gender == "f" and z < 2 and x in (2, 8):
                return
            if y == 6:
                if z in (3, 4) and x in (3, 7):
                    return (25, 56, 76) if z == 4 else markings[variant]
                if z == 2 and x in (2 + variant % 2, 8 - variant % 2):
                    return markings[variant]
                if gender == "m" and z == 5 and x in (3, 4, 6, 7):
                    return tuple(int(c * 0.67) for c in skin)
                if x == 5 and z == 1:
                    return tuple(int(c * 0.78) for c in skin)
            return tuple(min(255, c + (4 if z > 4 else 0)) for c in skin)
        save(f"sylph-{gender}{variant}", (11, 8, 9), head)


def wing(x, y, z):
    # A tapered, double-lobed leaf with a bright rib along its length.
    spine = 3 + (y // 4)
    width = min(y + 1, 4, 12 - y)
    if abs(x - spine) > width or z != (y // 4):
        return
    if x == spine or (y % 4 == 1 and x < spine):
        return (206, 243, 181)
    return (85, 181, 149) if (x + y) % 3 else (123, 213, 195)


save("sylph-wing", (10, 12, 3), wing)
save("sylph-hand", (3, 3, 4),
     lambda x, y, z: (144, 201, 173) if z or x != 2 else None)
