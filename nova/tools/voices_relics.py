"""Carve the four processional-road relics. Uses the native, uncompressed Alpha CUB layout."""
import argparse
import math
from pathlib import Path

from asset_paths import runtime_path
from grove_models import Cub


IRON = (68, 83, 85)
BRONZE = (157, 113, 63)
BRASS = (198, 158, 83)
EDGE = (216, 186, 118)
GRIP = (91, 66, 50)


def listening_coil():
    m = Cub(15, 10, 16)
    m.cross_section(1, 1, 1, 13, 8, 2, IRON)
    for x in (2, 11):
        m.box(x, 3, 3, 2, 4, 9, (87, 104, 99))
        m.box(x, 3, 11, 2, 4, 1, BRASS)
    m.box(4, 4, 5, 7, 2, 2, IRON)
    # Four turns are legible from either broad face. The bare mandrel shows
    # through on the back of each winding.
    for i in range(169):
        t = i / 168
        a = 8 * math.pi * t
        x = round(3 + 8 * t)
        y = round(4.5 + 2.7 * math.cos(a))
        z = round(7.5 + 3 * math.sin(a))
        copper = (192, 132, 74) if math.sin(a) > .3 else (145, 91, 56)
        m.box(x, y, z, 1, 2, 1, copper)
    m.box(10, 4, 12, 2, 2, 2, BRONZE)
    m.cross_section(8, 2, 14, 6, 6, 1, BRASS)
    m.box(9, 3, 15, 4, 4, 1, (64, 84, 82))
    m.box(10, 4, 15, 2, 2, 1, (40, 48, 50))
    m.box(2, 1, 3, 3, 1, 1, (94, 160, 145))
    return m


def caern_horn():
    m = Cub(17, 10, 15)
    sections = [(2, 2, 1), (4, 3, 2), (6, 3, 2), (8, 4, 2), (10, 5, 3),
                (12, 7, 3), (13, 9, 3), (13, 11, 4), (12, 13, 4)]
    for i, (cx, z, r) in enumerate(sections):
        metal = i in (2, 7)
        for x in range(max(0,cx-r), min(m.w,cx+r+1)):
            for y in range(5-r,6+r):
                ring = (x-cx)**2 + (y-5)**2
                if ring > r*r + 1:continue
                ivory = (202, 182, 138) if x >= cx else (168, 146, 109)
                shade = BRASS if metal and y<6 else BRONZE if metal else ivory
                if i == 8 and ring <= (r-1)**2:
                    shade = (87, 71, 56) if ring > 2 else (54, 46, 42)
                m.box(x,y,z,1,1,2,shade)
    m.box(1,4,1,3,3,2,(132,111,80))
    m.box(1,4,0,2,2,1,BRONZE)
    # The single long notch is the historical tally described on the tablet.
    m.box(13,1,12,1,1,2,(121,95,65))
    return m


def meridian_prism():
    m = Cub(15, 9, 18)
    for z, half in enumerate((1,2,3,4,4,4,4,4,3,2,1), start=4):
        for x in range(7-half,8+half):
            for y in range(4-half,5+half):
                if abs(x-7)+abs(y-4)>half:continue
                blue = (81, 157, 184) if x<7 else (133, 202, 207) if y<=4 else (79, 135, 161)
                m.box(x,y,z,1,1,1,blue)
    for i in range(170):
        a=2*math.pi*i/169
        m.box(round(7+6*math.cos(a)),3,round(9+7*math.sin(a)),1,2,1,BRASS if i<85 else BRONZE)
    m.box(6,3,1,3,3,3,IRON)
    m.cross_section(3,1,0,9,7,2,BRONZE)
    m.box(6,3,16,3,2,2,EDGE)
    m.box(5,3,10,1,1,2,(191,232,222))
    return m


def tuning_wedge():
    m = Cub(11, 8, 18)
    for z in range(9):
        width = 3 + 2 * min(3,z//2)
        x=(11-width)//2
        m.box(x,2,z,width,4,1,(102,111,107))
        m.box(x,1,z,width,1,1,(148,153,139))
    m.cross_section(1,0,9,9,7,2,BRONZE)
    m.box(3,2,11,5,3,5,GRIP)
    for z in (12,15):
        m.box(3,1,z,5,4,1,(131,96,63))
    m.cross_section(2,1,16,7,5,2,BRASS)
    # The smith stamped two hammers below the collar.
    for x,z in ((3,6),(4,7),(5,6),(6,7),(7,6)):
        m.box(x,1,z,1,1,1,(69,81,83))
    return m


if __name__ == "__main__":
    cli=argparse.ArgumentParser(description=__doc__)
    cli.add_argument("--out",type=Path,default=runtime_path("zz-nova-fieldcraft")/"models")
    out=cli.parse_args().out
    out.mkdir(parents=True,exist_ok=True)
    for name, make in (("listening-coil",listening_coil),("caern-horn",caern_horn),
                       ("meridian-prism",meridian_prism),("tuning-wedge",tuning_wedge)):
        make().save(out,name,prefix="zzzzzzzzz-")
