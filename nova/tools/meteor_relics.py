"""Build the three interlocking starfall fragments and their assembled pendulum."""
from pathlib import Path
from asset_paths import runtime_path
import argparse
import struct
from grove_models import Cub

SILVER=(145,159,159)
HIGHLIGHT=(209,206,166)
BRASS=(170,133,74)
IRON=(76,69,67)


def cinder():
    m=Cub(13,10,14)
    m.cross_section(2,1,1,9,8,4,IRON)
    m.cross_section(1,1,4,10,8,3,(101,77,66))
    m.cross_section(2,2,7,8,6,3,(113,80,60))
    m.cross_section(3,2,10,6,5,2,(90,71,66))
    for x,y,z,w,d,h in ((3,1,4,3,1,2),(5,1,5,2,1,3),(7,2,7,2,1,3),(8,3,9,1,2,2)):
        m.box(x,y,z,w,d,h,(227,117,54))
    m.box(4,1,5,2,1,1,(247,177,81))
    m.box(8,6,3,3,2,2,(139,100,69))
    return m


def glass():
    m=Cub(11,9,17)
    for x,y,z,w,d,h in ((4,3,0,3,3,2),(3,2,2,5,4,4),(2,1,6,7,6,5),(3,2,11,5,4,3),(5,3,14,2,2,3)):
        m.box(x,y,z,w,d,h,(83+z,159+z,175+z))
        m.box(x,y,z,1,d,h,(65+z,123+z,149+z))
        m.box(x+1,y,z,1,1,h,(162+z,213+z,215+z))
    m.box(5,2,1,3,3,1,BRASS)
    return m


def crescent():
    m=Cub(17,8,15)
    for x,z,w,h in ((1,8,2,5),(2,5,3,5),(4,3,3,4),(6,2,5,3),(10,3,3,4),(12,5,3,5),(14,9,2,5)):
        m.box(x,2,z,w,4,h,SILVER)
        m.box(x,1,z,w,1,h,(113,129,136))
        m.box(x,1,z+h-1,w,1,1,HIGHLIGHT)
    m.box(1,2,12,2,3,2,BRASS)
    m.box(14,2,13,2,3,2,BRASS)
    return m


def pendulum():
    m=Cub(19,9,24)
    for x in (3,14):
        m.box(x,4,13,2,2,6,(108,92,64))
        m.box(x+(1 if x==3 else -1),4,19,2,1,3,BRASS)
    m.box(6,4,21,7,1,2,HIGHLIGHT)
    for x,z,w,h in ((3,10,2,4),(5,8,2,4),(7,6,5,3),(12,8,2,4),(14,10,2,4)):
        m.box(x,2,z,w,4,h,SILVER)
        m.box(x,1,z+h-1,w,1,1,HIGHLIGHT)
    m.box(8,2,8,3,3,5,(81,151,175))
    m.box(8,1,10,1,1,2,(161,215,215))
    m.box(8,3,2,3,3,4,IRON)
    m.box(9,2,2,1,1,3,(234,139,63))
    m.box(9,4,1,1,1,1,BRASS)
    return m


if __name__=="__main__":
    parser=argparse.ArgumentParser()
    parser.add_argument("--out",type=Path,default=runtime_path("zz-nova-fieldcraft") / "models")
    destination=parser.parse_args().out
    destination.mkdir(parents=True,exist_ok=True)
    for build in (cinder,glass,crescent,pendulum):
        m=build()
        (destination/("zzzzzzzz-meteor-"+build.__name__+".cub")).write_bytes(struct.pack("<3I",m.w,m.d,m.h)+m.pixels)
