"""Generate fitted headwear, Imperial armor and three artifact fragments."""
import math
from pathlib import Path
from fauna_models import save

DEST = Path(__file__).resolve().parents[1] / "mods" / "wollay-items" / "models"


def headwear(kind):
    def sample(x, y, z):
        ring = max(abs(x)/5.5, abs(y)/5)
        if kind == "trail-hat":
            if z == 0 and abs(x) <= 7 and abs(y) <= 6:
                return (108, 78, 48)
            if ring <= 1 and 1 <= z <= 4 and (abs(x) < 4.5 or z < 4):
                return (100, 54, 33) if z == 2 else (171, 125, 68)
            if 3 <= z <= 8 and abs(x - 3 - (z-3)*.5) <= .5 and abs(y) <= .5:
                return (97,151,126)
        if kind == "river-bandanna":
            if .70 < ring <= 1.12 and z <= 2:
                return (76, 167, 166) if z == 2 else (49, 112, 135)
            if abs(x) < 1.5 and y < -4 and z < 4:
                return (69, 139, 157)
        if kind == "brass-spectacles":
            if y >= 4 and 1 <= z <= 4 and 1 <= abs(x) <= 5:
                if abs(x) in (1, 5) or z in (1, 4):
                    return (219, 164, 76)
                return (115, 173, 174)
            if (abs(x) >= 5 and abs(y) < 5 or abs(x) < 2 and y >= 4) and z == 3:
                return (159, 112, 55)
        if kind == "wildflower-crown":
            if .78 < ring < 1.12 and z == 1:
                return (84, 132, 76)
            if .8 < ring < 1.15 and 1 < z <= 3 and (abs(int(x+y)) % 4 < 2):
                return (251, 185, 107) if int(x-y) % 3 else (225, 134, 158)
        if kind == "festival-antlers":
            if .82 < ring < 1.12 and z == 1:
                return (95, 66, 45)
            if abs(y) <= 1 and 1 <= z < 11 and (
                abs(abs(x)-2.5-z*.43) < .8 or 4 <= z <= 8 and abs(abs(x)-5+z*.32) < .8):
                return (228, 194, 139) if z >= 8 else (161, 125, 90)
    return sample


def armor(kind):
    def sample(x, y, z):
        width = 5 if z < 3 else 6 if z < 9 else 5
        if abs(x) > width or abs(y) > 3.5 or (z > 8 and abs(x) < 2 and abs(y) < 2):
            return None
        if z == 2 and abs(y) >= 2:
            return (107, 72, 51) if abs(x) > 1 else (204, 160, 91)
        if kind == "steel":
            return (156, 172, 179) if z in (4,8) or abs(x) >= 4 else (98, 117, 132)
        if kind == "filament":
            return (113, 164, 163) if abs(x-y+z)%5 == 0 else (55, 76, 88)
        if kind == "rivet":
            if z % 3 == 1 and int(abs(x)) in (2,5):
                return (182, 177, 158)
            return (125, 85, 68) if z in (3,6,9) else (104, 65, 47)
        return (135, 145, 157) if (int(x+y) + z%2) % 3 else (76, 88, 103)
    return sample


def fragment(kind):
    def sample(x, y, z):
        r = math.hypot(x, y)
        if kind == "seal" and r < 4 and 1 < z < 5 and x + .5*y < 2:
            return (230,188,113) if z == 4 and abs(x-y)<1 else (154,107,65)
        if kind == "spindle" and (r <= 1 and z <= 8 or r <= 3.5 and z in (1, 6)):
            return (137,167,163) if z in (1,6) else (93,128,120)
        if kind == "lens" and r <= 4-abs(z-3)*.7 and z <= 6 and x-y < 3:
            return (122,201,211) if r <= 3 else (104,111,121)
    return sample


if __name__ == "__main__":
    DEST.mkdir(parents=True,exist_ok=True)
    for kind in ("trail-hat","river-bandanna","brass-spectacles","wildflower-crown","festival-antlers"):
        save(kind,(15,13,11),headwear(kind),DEST,"")
    for kind in ("steel","filament","rivet","mail"):
        save(kind,(13,8,11),armor(kind),DEST,"")
    for kind in ("seal","spindle","lens"):
        save(kind,(9,9,9),fragment(kind),DEST,"")
