"""Rebuild the freight, signed drawings, local glass and charters carried between the councils."""
from asset_paths import runtime_path
from fieldcraft_models import cub


def ribbon(east, highlight=False):
    if east:
        return (76, 146, 161) if highlight else (49, 93, 112)
    return (178, 86, 61) if highlight else (125, 60, 47)


def crate_wood(x, y, z):
    if (x + y + 2*z) % 7 == 0:
        return 153, 109, 65
    return (132, 91, 57) if (z // 2) % 2 else (166, 121, 76)


def glass(east, x, y, z):
    ax, ay = abs(x), abs(y)
    if ax <= 6 and ay <= 4 and (z == 0 or z <= 3 and (ax == 6 or ay == 4)):
        if ay == 4 and x in (-4, 4):
            return 94, 89, 75
        return crate_wood(x, y, z)
    if ax < 6 and ay < 4 and z <= 2:
        return (185, 157, 95) if (x+2*y) % 4 else (153, 131, 78)
    # Separate pieces of glass nest in the straw. Two remain long enough to show
    # their chipped ends above the edges of the slatted tray.
    for cx, cy, top, left in ((-3, -1, 10, True), (2, -1, 8, False), (0, 2, 6, False)):
        dx, dy = x-cx, y-cy
        width = 2 if z < top-2 else 1 if z < top else 0
        if 2 <= z <= top and abs(dx) <= width and abs(dy) <= 1 and abs(dx)+abs(dy) <= width+1:
            if z == top or dx == -width and (left or dy == 0):
                return (173, 218, 211) if east else (204, 207, 151)
            if dy < 0:
                return (110, 181, 178) if east else (145, 166, 102)
            return (73, 135, 149) if east else (99, 133, 91)


def freight(x, y, z):
    ax, ay = abs(x), abs(y)
    if ax <= 6 and ay <= 4 and z <= 6:
        if ax == 6 and ay == 4 and z < 6:
            return 88, 66, 48
        if z in (1, 5) and (ax == 6 or ay == 4):
            return (115, 114, 99) if x in (-4, 4) else (80, 83, 76)
        if ax in (4, 5) and z == 6:
            return 113, 119, 104
        return crate_wood(x, y, z)
    if ax <= 4 and ay <= 3 and z in (7, 8):
        # A coiled length of ochre canvas is lashed across the split wagon case.
        return (108, 58, 43) if ax == 2 else (196, 149, 84) if y < 0 else (176, 125, 72)
    if x == 0 and y == 0 and z == 9:
        return 169, 68, 51


def plans(east, x, y, z):
    if abs(x) <= 6 and abs(y) <= 4 and z in (1, 2):
        if z == 2 and (x == -3 and -2 <= y <= 2 or y == 2 and -3 <= x <= 3 or x == 3 and y >= 0):
            return (68, 100, 111) if east else (111, 85, 61)
        return (216, 196, 147) if z == 2 else (172, 146, 102)
    if abs(x) <= 6 and (abs(y+4) + abs(z-3) <= 2 or abs(y-4) + abs(z-3) <= 2):
        if x in (2, 3):
            return ribbon(east, z >= 4)
        if abs(x) == 6:
            return (150, 118, 81) if z == 3 and abs(y) == 4 else (203, 180, 128)
        return (229, 208, 156) if z >= 3 else (176, 151, 103)
    if 2 <= x <= 3 and abs(y) <= 2 and z == 3:
        return ribbon(east, True)


def charter(east, x, y, z):
    # Folded vellum inside a thin dark leather cover. The seal sits on a short
    # bifurcated ribbon, visible from the world and the rotating inventory view.
    ax, ay = abs(x), abs(y)
    if ax <= 5 and ay <= 6 and z == 0 and ax+ay <= 10:
        return (92, 66, 53) if east else (112, 76, 52)
    if ax <= 5 and ay <= 5 and z in (1, 2, 3) and ax+ay <= 9:
        if z == 3:
            if y >= 1 and (ax == 4-y//2 or y == 5):
                return 157, 131, 92
            if y == -3 and -3 <= x <= 2:
                return 101, 96, 79
            return 225, 207, 159
        return (195, 170, 121) if z == 1 else (236, 219, 175)
    if z == 3 and -7 <= y < -4 and x in (-1, 1):
        return ribbon(east, y % 2 == 0)
    if z in (4, 5) and abs(x) <= 2 and abs(y+1) <= 2 and abs(x)+abs(y+1) <= 3:
        if z == 5 and ((east and x == 0 and y in (-2, -1, 0)) or (not east and y == -1 and ax <= 1)):
            return 192, 153, 83
        return ribbon(east, z == 5 and y <= -1)


def build(out):
    out.mkdir(parents=True, exist_ok=True)
    prefix = 'z' * 44 + '-road-'
    cub(prefix+'axle-freight.cub', (13, 9, 10), freight, out)
    for east, town in ((False, 'alder'), (True, 'reach')):
        for label, dims, paint in (('glass', (13, 9, 11), glass),
                                   ('drawings', (13, 13, 6), plans),
                                   ('charter', (11, 15, 6), charter)):
            cub(prefix+town+'-'+label+'.cub', dims, lambda x,y,z:paint(east,x,y,z), out)


if __name__ == '__main__':
    build(runtime_path('zz-nova-fieldcraft') / 'models')
