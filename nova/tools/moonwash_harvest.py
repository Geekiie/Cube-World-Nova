"""Produce the flowering pads of the sand bed and the mineral fans below the moon tide."""
from asset_paths import runtime_path
from grove_models import Cub


def prickly_pear():
    m = Cub(23, 13, 27)
    def pad(cx, cy, bottom, width, depth, height, lean):
        for z in range(height):
            spread = min(width, 1+z, 1+(height-z)*2)
            axis = cx + round(lean*z/(height-1))
            for x in range(-spread, spread+1):
                for y in range(-depth, depth+1):
                    if abs(x) == spread and abs(y) == depth:
                        continue
                    warm = (x+spread)*15//max(1, 2*spread)
                    tint = (73+warm, 117+warm, 87+warm) if y < 0 else (85+warm,142+warm,100+warm)
                    if y == depth and (x+z*3)%9 == 0 and z%3 == 1:
                        tint = (189,174,120)
                    m.box(axis+x, cy+y, bottom+z, 1, 1, 1, tint)
    def flower(x, y, z, ripe):
        m.cross_section(x-2,y-2,z,5,5,2,(154,67,97) if ripe else (114,70,125))
        m.box(x-1,y-1,z+2,3,3,2,(211,100,131))
        for dx,dy in ((-2,0),(2,0),(0,-2),(0,2)):
            m.box(x+dx,y+dy,z+3,1,1,2,(245,166,157))
        m.box(x,y,z+3,1,1,1,(240,192,100))
    pad(11,6,0,4,2,14,0)
    pad(11,6,9,4,2,12,2)
    pad(9,7,7,3,2,11,-5)
    pad(14,4,8,3,2,9,4)
    flower(13,6,20,True)
    flower(4,7,17,False)
    flower(18,4,16,True)
    return m


def moonwash():
    m = Cub(17, 15, 15)
    m.cross_section(1,2,0,15,11,2,(74,77,84))
    m.cross_section(3,3,2,11,9,1,(91,105,103))
    def crystal(x,y,base,height,lean):
        for z in range(height):
            offset = round(z*lean/(height-1))
            radius = 1 if z<height-2 else 0
            m.box(x+offset-radius,y,base+z,radius*2+1,1,1,(130,180,177))
            m.box(x+offset,y-1,base+z,1,2,1,(163,201,189))
            if z == height-1:
                m.box(x+offset,y,base+z,1,1,1,(209,224,199))
    for x,y,height,lean in ((7,7,12,-2),(9,7,11,2),(6,8,8,-3),(10,8,7,4),
                            (9,5,7,2),(6,5,6,-2),(8,9,6,0),(4,7,4,-2),(12,6,4,2)):
        crystal(x,y,2,height,lean)
    return m


if __name__ == "__main__":
    directory = runtime_path("zz-nova-fieldcraft") / "models"
    prickly_pear().save(directory, "painted-pear", "zzzzzzzzzzzzzzzz-")
    moonwash().save(directory, "moonwash-crystal", "zzzzzzzzzzzzzzzz-")
