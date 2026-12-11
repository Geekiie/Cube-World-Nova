"""Build the meadow, orchard and sea-cave voxel studies in the Alpha CUB format."""
from asset_paths import runtime_path
from grove_models import Cub


def wildflowers(bells):
    m = Cub(19, 15, 22)
    for i, (x, y, height, bend) in enumerate(((5, 6, 11, -2), (9, 8, 18, 2), (14, 5, 13, -1))):
        for z in range(height):
            cx = x + round(bend*z/height)
            m.box(cx, y, z, 1, 1, 1, (76, 117+4*i, 63))
            if z in (3, 7):
                sign = 1 if (z+i)%2 else -1
                m.box(min(cx,cx+2*sign), y, z, 3, 2, 1, (89, 135, 72))
                m.box(cx+3*sign, y, z+1, 1, 2, 1, (109, 147, 79))
        cx = x+bend
        if bells:
            m.box(cx, y, height, 3, 1, 1, (99, 126, 65))
            m.cross_section(cx, y-2, height-3, 5, 5, 3, (154, 115, 177))
            for dx,dy in ((0,0),(4,0),(1,2),(3,-1)):
                m.box(cx+dx, y+dy-1, height-4, 1, 1, 1, (201, 161, 204))
        else:
            for dx,dy in ((-2,0),(2,0),(0,2),(0,-2)):
                m.box(cx+dx-1,y+dy-1,height-1,3,3,1,(200,121+6*i,105))
                m.box(cx+dx-1,y+dy-1,height,2,2,1,(242,173,142))
            m.box(cx,y,height,2,2,2,(223,186,86))
    return m


def orchard_spray():
    m = Cub(21, 15, 22)
    for height in range(15):
        m.box(10, 7, height, 2, 2, 1, (102, 97, 62))
    for x,y,z in ((4,6,13),(15,8,16),(10,6,19)):
        for i in range(6):
            m.box(10+round((x-10)*i/5),7+round((y-7)*i/5),z-7+i,2,2,2,(89,117,75))
        for dx,dy in ((-2,0),(2,0),(0,2),(0,-2)):
            m.cross_section(x+dx-1,y+dy-1,z-1,4,4,2,(230,167,170))
            m.box(x+dx,y+dy,z+1,2,2,1,(247,212,197))
        m.box(x,y,z,2,2,2,(231,194,102))
    return m


def pollen_fold():
    m = Cub(13, 12, 10)
    m.cross_section(1,1,0,11,10,2,(95,115,66))
    m.cross_section(2,2,2,9,8,3,(141,139,80))
    for x,y,z in ((3,4,4),(5,6,5),(8,3,4),(8,7,4),(6,4,6)):
        m.box(x,y,z,3,2,2,(213,157,82))
        m.box(x+1,y,z+2,2,2,1,(248,209,119))
    m.box(3,1,4,2,3,3,(222,161,163))
    return m


def moon_shell():
    m = Cub(15, 11, 12)
    m.cross_section(1,2,0,13,8,2,(66,88,85))
    for x in range(2,13):
        tip=10-abs(x-7)
        for z in range(1,tip+1):
            y=4+round(z*.35)
            tint=(133,185,170) if (x+1)%3 else (187,218,192)
            m.box(x,y,z,1,2,1,tint)
    m.cross_section(5,2,2,5,5,4,(173,217,194))
    m.box(6,2,4,3,3,2,(218,237,209))
    return m


def orchard_cup():
    m = Cub(17, 15, 15)
    # The camp potter leaves a dark foot and a thumb-rest on the loop handle.
    m.cross_section(3, 3, 1, 9, 9, 2, (95, 76, 70))
    m.cross_section(2, 2, 3, 11, 11, 6, (157, 123, 110))
    m.cross_section(1, 1, 9, 13, 13, 3, (193, 158, 142))
    m.cross_section(2, 2, 11, 11, 11, 1, (94, 68, 55))
    m.cross_section(3, 3, 11, 9, 9, 1, (167, 125, 72))
    m.box(5, 4, 12, 3, 2, 1, (237, 193, 172))
    m.box(8, 6, 12, 2, 2, 1, (215, 160, 157))
    m.box(12, 6, 4, 4, 3, 2, (146, 109, 98))
    m.box(15, 6, 5, 2, 3, 5, (165, 126, 114))
    m.box(13, 6, 9, 4, 3, 2, (197, 156, 140))
    for x,z in ((3, 5), (5, 6), (7, 7), (9, 6)):
        m.box(x, 1, z, 2, 1, 1, (204, 173, 151))
    return m


if __name__ == "__main__":
    output=runtime_path("zz-nova-fieldcraft")/"models"
    for name,model in (("meadow-bell",wildflowers(True)),("meadow-poppy",wildflowers(False)),
                       ("orchard-spray",orchard_spray()),("pollen-fold",pollen_fold()),("moon-shell",moon_shell())):
        model.save(output,name,"zzzzzzzzzzzzzzzzzzz-")
    orchard_cup().save(runtime_path("zz-nova-fieldcraft") / "models", "orchard-cup", "zzzzzzzzzzzzzzzzzzzzz-")
