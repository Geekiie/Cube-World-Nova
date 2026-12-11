"""Rebuild the three customary furnishings in each inhabited market inn."""
import argparse
from pathlib import Path

from asset_paths import runtime_path
from grove_models import Cub


PREFIX = "z" * 76 + "-wayside-"


def muddy_boots():
    """Two differently worn road boots turned out on opposite sides of the mat."""
    m = Cub(34, 25, 17)
    bark, thread, binding = (116, 75, 46), (181, 131, 75), (78, 55, 40)
    # Reed plaits run lengthwise, with a lighter strip at each bound edge.
    m.cross_section(1, 1, 0, 32, 20, 1, (122, 105, 72))
    for y in range(2, 20, 3):
        m.box(2, y, 0, 30, 1, 1, (151, 129, 82))
    for x in (1, 30):
        m.box(x, 3, 0, 2, 16, 1, (102, 79, 57))
    for x, y, height, hide in [(4, 4, 11, bark), (19, 2, 13, (136, 87, 50))]:
        m.cross_section(x, y, 1, 10, 16, 2, (69, 53, 38))
        m.cross_section(x, y+2, 3, 10, 13, 2, hide)
        m.cross_section(x+1, y+8, 5, 8, 7, 1, (156, 106, 64))
        m.cross_section(x, y+1, 5, 10, 8, height-5, hide)
        # A true empty opening, with a shaded lining and a turned leather cuff.
        m.cross_section(x-1, y, height, 12, 10, 2, thread)
        m.cross_section(x+1, y+2, height-1, 8, 6, 2, binding)
        m.box(x+2, y+3, height, 6, 4, 2, (0, 0, 0))
        m.box(x+2, y+3, height-1, 6, 4, 1, (52, 43, 36))
        for z in (6, 8):
            m.box(x+3, y+9, z, 4, 1, 1, thread)
        m.box(x+1, y+3, height+1, 2, 1, 2, binding)
        m.box(x+1, y+2, 3, 1, 4, 2, (139, 112, 69))
        m.box(x+4, y+14, 3, 3, 1, 1, (168, 135, 77))
    for x,y in ((5, 19),(10, 21),(23, 19),(25, 22),(14, 23)):
        m.cross_section(x, y, 0, 4, 2, 1, (135, 108, 64))
    return m


def road_atlas():
    """An open road map held to a sloping oak desk with two boxwood rollers."""
    m = Cub(42, 31, 28)
    oak, edge, dark = (129, 88, 54), (165, 119, 70), (87, 64, 46)
    # The pedestal surrounds the one solid supporting block. Framed panels and
    # cleated sides remain visible when someone walks around the back of the map.
    m.cross_section(11, 6, 0, 20, 19, 2, dark)
    m.box(13, 8, 2, 16, 15, 12, oak)
    for x in (12, 28):
        m.box(x, 7, 2, 2, 17, 13, edge)
    for y in (7, 22):
        m.box(14, y, 3, 14, 2, 2, dark)
        m.box(14, y, 11, 14, 2, 2, dark)
        m.box(20, y, 5, 2, 2, 6, edge)
    for y in range(31):
        height = 14 + y // 4
        m.box(1, y, height, 40, 1, 2, oak)
        if y in (0, 29):
            m.box(0, y, height+1, 42, 2, 1, edge)
        # An oak rail and two triangular end cheeks support the distant, uphill edge.
        if y > 4:
            m.box(5, y, 13, 2, 1, height-12, dark)
            m.box(35, y, 13, 2, 1, height-12, dark)
        if y in (6, 25):
            m.box(5, y, 12, 32, 2, 2, oak)
    paper, fold = (223, 203, 151), (192, 165, 115)
    for y in range(4, 27):
        z=16+y//4
        m.box(5, y, z, 30, 1, 1, paper if y not in (11, 20) else (212, 190, 137))
        m.box(5, y, z, 1, 1, 1, fold)
        if y%4 in (0, 3):
            m.box(34, y, z, 1, 1, 1, fold)
        # River and two branches of the old road occupy different colors.
        river=10+(y-4)//4+(2 if 12<=y<=18 else 0)
        m.box(river, y, z, 2, 1, 1, (98, 144, 146))
        road=27-(y-4)//2
        m.box(road, y, z, 1, 1, 1, (156, 100, 66))
        if 9<=y<=18:
            m.box(24+(y-9)//3, y, z, 1, 1, 1, (156, 100, 66))
    for x,y in ((26,7),(18,22),(26,15)):
        m.box(x,y,16+y//4,2,1,1,(98,80,64))
        m.box(x,y,17+y//4,1,1,1,(168,91,57))
    for y in (4,25):
        z=16+y//4
        m.cross_section(4,y-1,z,32,3,2,(208,184,130))
        for x in (3,35):
            m.box(x,y,z,1,1,2,(158,111,62))
    m.cross_section(35,4,17,5,5,3,(71,92,92))
    m.box(36,5,20,3,3,1,(155,151,112))
    m.box(37,6,20,1,1,1,(61,65,60))
    for i in range(6):
        m.box(37-i//2,7+i//2,20+i,1,1,1,(178,140,84) if i<2 else (222,212,171))
    return m


def hearth_stew():
    """A broad two-eared copper pot, real broth, a worn ladle and a serving crock."""
    m = Cub(34, 28, 25)
    soot, iron, rim = (71, 64, 55), (79, 82, 76), (188, 138, 83)
    m.cross_section(5,4,0,21,19,2,(112,104,88))
    m.cross_section(7,6,2,17,15,7,soot)
    m.box(10,19,3,11,2,4,(133,77,45))
    for x in (10,14,18):
        m.box(x,20,3,2,2,1,(211,132,61))
    # The casting flares up from a small foot. Chamfered outlines on every
    # successive ring leave real space at the four corners under the handles.
    def ring(x_radius,y_radius,z,height,color):
        for y in range(-y_radius,y_radius+1):
            for x in range(-x_radius,x_radius+1):
                if (x*y_radius)**2+(y*x_radius)**2<=x_radius*x_radius*y_radius*y_radius:
                    m.box(15+x,13+y,z,1,1,height,color)
    ring(7,6,9,2,iron)
    ring(8,7,11,1,(125,84,60))
    ring(9,8,12,2,(146,91,60))
    ring(10,9,14,2,(163,102,67))
    ring(11,10,16,2,(173,112,69))
    ring(12,11,18,2,rim)
    ring(10,9,19,1,(159,88,49))
    ring(9,8,19,1,(184,110,60))
    for x,y,c in ((10,8,(214,165,86)),(18,9,(140,151,73)),(15,15,(209,130,62)),
                  (8,17,(135,148,72)),(20,14,(214,172,101)),(12,12,(116,127,67))):
        m.box(x,y,19,3,2,1,c)
        m.box(x+1,y,20,1,1,1,c)
    for x in (2,25):
        m.box(x,9,16,4,2,2,iron)
        m.box(x,14,16,4,2,2,iron)
        m.box(1 if x==2 else 28,9,16,2,7,2,(132,123,98))
    # The ladle dips into the broth, its handle on the crock side. A hollow cup
    # stands on a low oak board for the keeper's cooked portions.
    m.cross_section(17,11,20,5,4,1,(198,154,91))
    for i in range(8):
        m.box(20+i//2,13+i,20+i//3,2,2,1,(170,125,73))
    m.box(23,20,0,11,7,1,(139,100,60))
    m.cross_section(26,21,1,6,5,4,(161,117,77))
    m.cross_section(26,21,5,6,5,1,(218,187,128))
    m.box(27,22,5,4,3,1,(117,76,53))
    return m


def generate(output):
    output.mkdir(parents=True, exist_ok=True)
    for name, model in (("walking-boots",muddy_boots()),("reading-desk",road_atlas()),("stew-pot",hearth_stew())):
        model.save(output, name, PREFIX)


if __name__=="__main__":
    parser=argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--out",type=Path,default=runtime_path("zz-nova-fieldcraft")/"models")
    generate(parser.parse_args().out)
