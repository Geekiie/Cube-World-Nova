"""Build the journal waystone, weathered disguises and the brass listening charm."""
from pathlib import Path
from asset_paths import runtime_path
import argparse
import struct
from grove_models import Cub


WOOD=(111,76,49); DARK=(67,49,41); EDGE=(155,114,70); BRASS=(205,158,75)
STONE=(119,126,119); PALE=(191,186,154); LEAF=(82,121,71); IRIS=(213,156,74)


def waystone():
    m=Cub(21,17,27)
    m.box(1,1,0,19,15,2,(89,95,89));m.box(3,2,2,15,13,3,STONE)
    m.box(6,7,5,9,6,15,STONE);m.box(7,8,20,7,4,2,(144,149,136))
    m.box(9,6,10,1,1,7,(91,98,89));m.box(10,6,14,2,1,1,(91,98,89))
    m.box(4,1,5,13,7,1,DARK);m.box(5,1,6,5,6,2,(196,177,133));m.box(11,1,6,5,6,2,(222,205,158))
    for y in (2,4,5): m.box(6,y,8,3,1,1,(137,118,87));m.box(12,y,8,3 if y!=4 else 2,1,1,(137,118,87))
    m.box(10,0,5,1,7,2,(164,95,74));m.box(15,10,18,2,1,3,LEAF)
    return m


def aged_waystone(flourished):
    m=waystone()
    # Lichen follows the north shoulder and creeps across the stepped plinth.
    for x,y,z,w,d,h in ((5,7,5,2,3,5),(6,7,10,1,4,5),(7,7,15,2,1,3),
                        (3,11,5,4,3,1),(8,12,5,6,2,1),(13,10,5,3,3,1)):
        m.box(x,y,z,w,d,h,(85,105,74))
    m.box(7,7,17,3,1,1,(131,146,102))
    m.box(2,5,2,2,5,1,(96,122,79))
    if flourished:
        # Two ivy runners leave the open journal and its ribbon legible.
        for x,y,z,w,d,h in ((14,8,5,2,3,6),(13,8,11,3,2,3),(14,9,14,1,2,4),
                            (13,10,18,3,1,3),(10,8,21,5,2,1),(5,3,5,2,1,2)):
            m.box(x,y,z,w,d,h,(70,103,67))
        for x,y,z in ((12,7,12),(15,8,15),(12,9,19),(8,8,21),(4,6,6)):
            m.box(x,y,z,2,2,1,(108,141,85))
        for x,y,z in ((3,9,5),(16,11,5),(5,12,6)):
            m.box(x,y,z,1,1,3,(80,115,71))
            m.box(x-1,y,z+3,3,1,1,(185,166,166))
            m.box(x,y-1,z+3,1,3,1,(204,183,173))
            m.box(x,y,z+3,1,1,1,(211,172,99))
    return m


def water_memorial(age):
    """A low lashed float holds a sealed journal, a signal lamp and a salt-worn marker."""
    m=Cub(23,19,27)
    dark=(80,65,49)
    timber=(137,105,70)
    gold=(193,150,71)
    bone=(220,205,159)
    for side in (2,15):
        m.box(1,side,1,21,3,3,dark)
        m.box(2,side,3,19,3,2,timber)
        m.box(3,side,1,3,3,2,(114,83,56))
    for i,x in enumerate((4,7,10,13,16)):
        m.box(x,2,4,3,15,2,((151,117,76),(130,95,63),(164,125,82))[i%3])
    for y in (3,15):
        for x in (5,17):
            m.box(x,y,3,1,3,4,(191,161,101))
    m.box(11,11,6,3,3,15,(111,81,56))
    m.box(9,10,20,7,5,1,dark)
    m.box(10,11,21,5,3,3,(223,179,97))
    m.box(11,10,21,3,1,3,(240,205,132))
    for x in (9,15):
        m.box(x,10,20,1,5,5,gold)
    m.box(9,10,24,7,5,1,dark)
    m.box(11,11,25,3,3,1,gold)
    m.box(4,6,6,8,5,2,(99,74,54))
    m.box(5,6,8,6,4,1,bone)
    m.box(7,5,7,1,6,3,(124,86,71))
    if age:
        for x,y in ((3,2),(6,15),(18,3),(14,16),(10,4)):
            m.box(x,y,3,3,2,2,(144,153,123))
            m.box(x,y,5,1,2,1,(192,190,156))
    if age==2:
        for x,y in ((2,14),(4,12),(6,13),(17,2),(18,4),(15,5)):
            m.box(x,y,3,2,3,1,(93,116,81))
        m.box(11,10,11,1,2,7,(118,137,94))
        m.box(10,10,15,2,1,2,(144,152,109))
    return m


def timber():
    m=Cub(24,21,31);m.box(7,7,0,8,8,24,WOOD)
    for x,y in ((3,9),(12,4),(14,12)): m.box(x,y,0,7,3,2,DARK)
    for x,y,z,w,d,h in ((3,8,13,7,5,5),(1,6,17,11,9,5),(13,9,17,7,5,4),(10,9,21,13,8,5),(5,5,21,12,10,5),(6,6,26,9,8,4)):
        m.box(x,y,z,w,d,h,LEAF if z>16 else WOOD)
    m.box(8,6,9,2,1,1,IRIS);m.box(12,6,9,2,1,1,IRIS);m.box(9,6,5,3,1,1,DARK)
    return m


def peddler():
    m=Cub(25,17,24)
    m.box(1,4,4,23,12,3,WOOD);m.box(2,5,7,20,8,2,EDGE)
    for x in (2,21):
        m.box(x,6,1,2,5,4,DARK);m.box(x,12,8,1,1,12,DARK)
    for x in range(1,24):
        m.box(x,2,19,1,14,2,(66,121,123) if (x//4)%2 else (198,169,112))
        m.box(x,1,17,1,2,2,(76,129,126) if (x//4)%2 else PALE)
    m.box(8,9,9,8,5,5,(92,73,93));m.box(9,9,14,6,5,4,DARK);m.box(10,8,15,1,1,1,IRIS);m.box(13,8,15,1,1,1,IRIS)
    for x in (4,17):m.box(x,4,9,4,3,2,(141,88,63))
    return m


def cottage():
    m=Cub(30,23,27);m.box(2,2,0,26,19,2,STONE);m.box(4,4,2,22,15,13,(180,160,122))
    for x in (4,12,24):m.box(x,3,2,2,1,13,DARK)
    m.box(6,3,2,5,1,9,WOOD);m.box(16,3,6,6,1,5,DARK);m.box(17,2,8,4,1,1,(191,147,77))
    for j in range(11):
        m.box(2,1+j,15+j//2,26,1,2,(99+j*2,100+j*2,89+j))
        m.box(2,21-j,15+j//2,26,1,2,(94+j,95+j,86+j))
    m.box(21,12,19,3,3,6,STONE);m.box(20,11,25,5,5,1,(112,114,106));return m


def hoard():
    m=Cub(25,17,19);m.box(2,2,1,21,13,9,WOOD);m.box(1,1,10,23,15,2,DARK)
    m.box(2,2,12,21,13,3,EDGE);m.box(4,4,15,17,9,2,WOOD)
    for x in (5,18):m.box(x,1,2,2,1,10,BRASS);m.box(x,1,12,2,14,3,BRASS)
    m.box(11,0,8,4,2,5,BRASS);m.box(12,0,9,1,1,2,DARK)
    for x in (7,17):m.box(x,1,11,2,1,1,IRIS)
    return m


def charm():
    m=Cub(15,9,17)
    for x in (2,11):m.box(x,4,9,2,1,5,DARK)
    m.box(3,4,14,9,1,2,WOOD);m.box(1,3,10,2,3,2,BRASS)
    m.box(6,4,8,3,2,3,BRASS);m.box(5,3,3,5,4,5,BRASS)
    m.box(4,2,2,7,6,2,(163,113,60));m.box(7,4,0,2,2,2,IRIS);return m


if __name__=="__main__":
    parser=argparse.ArgumentParser()
    parser.add_argument("--out",type=Path,default=runtime_path("zz-nova-fieldcraft") / "models")
    out=parser.parse_args().out;out.mkdir(parents=True,exist_ok=True)
    for name,build in (("legacy-waystone",waystone),("mimic-tree",timber),("mimic-peddler",peddler),
                       ("mimic-cottage",cottage),("mimic-coffer",hoard),("mimic-chime",charm)):
        m=build();(out/("zzzzz-"+name+".cub")).write_bytes(struct.pack("<3I",m.w,m.d,m.h)+m.pixels)
    for name,flourished in (("lichen",False),("ivy",True)):
        aged_waystone(flourished).save(out,"grave-"+name,prefix="zzzzzzzzzzz-")

    for age,name in enumerate(("new","salt","weed")):
        water_memorial(age).save(out,"journal-float-"+name,prefix="z"*71+"-")
