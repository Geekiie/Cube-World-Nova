"""Hand-built ordinary market loads for the weighhouse, inventory and river quay."""
from pathlib import Path
from struct import pack

PREFIX = 'z' * 50 + '-freight-'


def model(kind):
    size = 15, 11, 12
    voxel = {}
    oak, dark, hoop = (146, 104, 69), (100, 72, 52), (79, 85, 84)
    rope, chalk = (191, 159, 102), (222, 214, 181)

    def put(x, y, z, color):
        if all(0 <= v < limit for v, limit in zip((x, y, z), size)):
            voxel[x, y, z] = color

    def box(x0, x1, y0, y1, z0, z1, color):
        for x in range(x0, x1 + 1):
            for y in range(y0, y1 + 1):
                for z in range(z0, z1 + 1):
                    put(x, y, z, color)

    def bulb(x, y, z, radius, color):
        for dx in range(-radius, radius + 1):
            for dy in range(-radius, radius + 1):
                for dz in range(-radius, radius + 1):
                    if dx*dx + dy*dy + dz*dz < (radius + .3)**2:
                        put(x + dx, y + dy, z + dz, color)

    if kind == 'slate':
        # A wax tablet in an oiled frame. Tally marks are cut in groups of five.
        box(1, 13, 1, 9, 0, 1, dark)
        box(2, 12, 2, 8, 2, 2, (81, 94, 89))
        for x in (3,5,7,9):
            box(x,x,4,6,2,2,chalk)
        for x in range(3,10):
            put(x,4+(x-3)//3,2,(179,175,149))
        box(12,12,3,7,3,3,(192,159,104))
        put(12,2,3,chalk)
    elif kind == 'line':
        # The hollow bight and lighter twisted strands read from both sides.
        for y in (3,4,6,7):
            for x in range(2,13):
                for z in range(1,11):
                    radius=((x-7)/5)**2+((z-6)/4.6)**2
                    if .40<radius<=1.1:
                        put(x,y,z,rope if (x+z+y)%4 else (150,117,73))
        for x in range(4,11):
            put(x,5,10,(164,130,79))
        for z in range(0,6):
            put(11,7,z,(175,138,85))
            if z%2:put(12,7,z,rope)
    elif kind == 'scales':
        brass, patina = (181, 143, 75), (111, 110, 76)
        box(3, 11, 2, 8, 0, 0, dark)
        box(5, 9, 4, 6, 1, 2, hoop)
        box(7, 7, 5, 5, 3, 10, brass)
        box(1, 13, 5, 5, 10, 10, brass)
        put(7, 5, 11, chalk)
        for x in (3, 11):
            for side in (-1, 1):
                for h in range(5):
                    put(x + side * (h // 2), 5, 9-h, patina)
            box(x-2,x+2,3,7,5,5,brass)
            box(x-1,x+1,4,6,4,4,patina)
        box(9, 10, 2, 3, 1, 2, hoop)
    elif kind == 'cotton':
        for x in range(1, 14):
            for y in range(1, 10):
                for z in range(0, 10):
                    if sum([x in (1, 13), y in (1, 9), z in (0, 9)]) >= 2:
                        continue
                    c = ((218, 204, 168), (224, 212, 179), (212, 199, 164))[(x//2 + z//3 + y//2) % 3]
                    if x in (4, 10) or (z in (2, 6) and x in (3, 5, 9, 11)):
                        c = (137, 105, 66)
                    put(x, y, z, c)
        box(4, 5, 3, 6, 9, 10, rope)
    elif kind == 'iron':
        box(1, 13, 1, 9, 0, 1, dark)
        for x in (1, 6, 11):
            for y in (1, 6):
                box(x, x+2, y, y+3, 2, 5, (99, 110, 111))
                box(x, x+2, y, y+3, 5, 5, (138, 147, 143))
        for x in (4, 9):
            box(x, x+2, 2, 8, 6, 7, (107, 119, 116));box(x, x+2, 3, 7, 8, 8,(152, 158, 149))
        for x in (3, 11):
            box(x, x, 1, 9, 4, 5, hoop)
    else:
        for x in range(1, 14):
            for y in range(1, 10):
                rounded = (x in (1, 13) and y in (1, 9))
                if rounded and kind != 'chest':
                    continue
                box(x, x, y, y, 0, 1, dark if x % 4 == 1 else oak)
                if x in (1, 13) or y in (1, 9):
                    for z in range(2, 5 if kind != 'chest' else 8):
                        put(x, y, z, (166, 126, 80) if (x+y+z//2) % 3 else dark)
        if kind == 'roots':
            for x, y, z in [(4,4,5),(7,6,6),(10,4,5),(10,7,4)]:
                bulb(x, y, z, 2, (187, 145, 87));put(x, y+1, z+2, (103, 132, 82));put(x+1, y+1, z+3, (121, 151, 91));put(x+2,y,z-1,(160,116,67))
            box(2, 2, 4, 6, 3, 7, rope);box(12, 12, 4, 6, 3, 7, rope);box(3, 11, 5, 5, 8, 8, rope)
        elif kind == 'caps':
            box(2, 12, 2, 8, 2, 3, (76, 92, 83))
            for x,y,z in [(4,4,6),(10,4,6),(7,7,7)]:
                box(x,x,y,y,3,z,(204,172,131));bulb(x,y,z,2,(92,102,147));box(x-1,x+1,y-1,y+1,z+1,z+1,(141,143,182));put(x,y,z+2,(181,173,182))
            box(1, 1, 2, 2, 4, 9, dark);box(13, 13, 2, 2, 4, 9, dark);box(1, 13, 2, 3, 10, 10, (111,137,119))
        else:
            for y in range(1,10):box(1,13,y,y,7,7,oak if y%3 else dark)
            for x in (3,11):box(x,x,1,9,8,8,hoop)
    labelZ = 4 if kind != 'cotton' else 5
    if kind not in ('scales','slate','line'):
        box(6, 9, 1, 1, labelZ, labelZ + 2, chalk);put(7,1,labelZ+1,(94,91,73));put(8,1,labelZ+1,(140,96,65))
    return pack('<3i',*size) + b''.join(bytes(voxel.get((x,y,z),(0,0,0))) for z in range(size[2]) for y in range(size[1]) for x in range(size[0]))


if __name__ == '__main__':
    folder = Path(__file__).resolve().parents[1] / 'additions/zz-nova-fieldcraft/models'
    for family in ('cotton','roots','iron','caps','chest','scales'):
        (folder/(PREFIX+family+'.cub')).write_bytes(model(family))
    for tool in ('slate','line'):
        (folder/('z'*51+'-quay-'+tool+'.cub')).write_bytes(model(tool))
