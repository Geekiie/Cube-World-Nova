"""Build the original creature parts used by the Wollay fauna patch."""
import math
import struct
from pathlib import Path

DEST = Path(__file__).resolve().parents[1] / "mods" / "wollay-fauna" / "models"


def save(name, shape, paint, destination=DEST, prefix="wr-"):
    w, d, h = shape
    data = bytearray()
    for z in range(h):
        for y in range(d):
            for x in range(w):
                rgb = paint(x-(w-1)/2, y-(d-1)/2, z)
                data.extend(rgb or (0, 0, 0))
    (destination / f"{prefix}{name}.cub").write_bytes(struct.pack("<iii", *shape) + data)


def moth_body(x, y, z):
    if (x/3)**2 + (y/6)**2 + ((z-4)/3.5)**2 <= 1:
        return (204, 236, 122) if abs(y+1) < 1.5 or abs(y-3) < 1 else (80, 124, 102)


def moth_head(x, y, z):
    if abs(abs(x)-(z-2)/2) < 1 and 5 <= z <= 10 and abs(y) <= 1:
        return (232, 229, 152)
    if (x/4)**2 + (y/3)**2 + ((z-3)/3)**2 <= 1.1:
        return (57, 179, 169) if abs(x) > 2 and z > 2 and y < 1 else (232, 224, 167)


def moth_wing(x, y, z):
    # Asymmetric forewing and a scalloped hindwing share the root. Alpha mirrors the pair.
    fore = ((x-2)/7)**2 + ((y+3)/6)**2
    hind = ((x+1)/5.5)**2 + ((y-4)/5)**2
    if min(fore, hind) > 1 or abs(z-(1+int((x+8)/7))) > 0.6:
        return None
    spot = math.hypot(x-3, y+4)
    if 1 <= spot <= 2.8:
        return (242, 210, 97)
    if spot < 1:
        return (42, 62, 83)
    if min(fore, hind) > .68 or abs(y - .55*x) < .8:
        return (61, 91, 86)
    return (165, 237, 190) if fore < hind else (115, 201, 197)


def hart_skull(x, y, z):
    ax = abs(x)
    if 8 <= z <= 23:
        beam = 3.5 + (z-8)*.46
        tine = 6.5 - (z-14)*.26
        if abs(y-1) <= 1.5 and (abs(ax-beam) < 1.4 or 14 <= z <= 20 and abs(ax-tine) < 1):
            return (253, 157, 51) if z > 18 else (109, 67, 53)
    if (x/6.7)**2 + (y/7)**2 + ((z-7)/5.6)**2 < 1:
        if ax >= 4 and y < -1 and 7 <= z <= 9:
            return (255, 179, 48)
        return (87, 57, 52) if z < 6 else (114, 80, 66)
    if ax <= 3.5 and -8 <= y <= -3 and 2 <= z <= 6:
        return (60, 44, 44)


def hart_body(x, y, z):
    if (x/8)**2 + (y/12)**2 + ((z-7)/6.8)**2 > 1:
        return None
    if abs(abs(x) - (z*.58 + y*.15)) < .8 and z > 5:
        return (214, 107, 43)
    return (80, 57, 49) if z < 7 else (107, 76, 59)


def oracle_mask(x, y, z):
    ax = abs(x)
    if 2 <= z <= 14 and ax <= 6.8-(max(0,z-10)*.75) and abs(y) <= 4:
        if y < -2 and 3 <= z <= 11 and ax < 5:
            if 7 <= z <= 8 and ax >= 1.5:
                return (124, 251, 197)
            return (51, 64, 65)
        return (59, 98, 96) if z >= 11 or ax >= 5 else (46, 76, 83)
    if ax >= 4 and 8 <= z <= 16 and abs(ax-3-(z-6)*.55) < .9 and abs(y) <= 1:
        return (163, 175, 139)


def oracle_mantle(x, y, z):
    width = 4.2 + (14-z)*.32
    if abs(x) > width or abs(y) > width*.62 or z < int(abs(x*1.2+y)) % 4:
        return None
    if abs(abs(x)-(15-z)*.24) < 1.0 and y < 0 or z in (10, 11):
        return (105, 178, 152)
    return (40, 71, 77) if abs(x) < width*.72 else (65, 103, 102)


if __name__ == "__main__":
    DEST.mkdir(parents=True, exist_ok=True)
    for name, shape, painter in [
        ("lumen-body", (7,13,9), moth_body), ("lumen-head",(11,7,11),moth_head),
        ("lumen-wing",(19,21,5),moth_wing), ("cinder-antlers",(25,17,24),hart_skull),
        ("cinder-body",(17,25,15),hart_body), ("oracle-mask",(19,9,17),oracle_mask),
        ("oracle-mantle",(21,13,15),oracle_mantle),
    ]:
        save(name, shape, painter)
