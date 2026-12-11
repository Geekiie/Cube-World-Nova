"""Carve the twelve tools carried in the lower town workings."""
import argparse
import math
import struct
from pathlib import Path

from asset_paths import runtime_path
from grove_models import Cub

LEATHER=(83,58,41)
OAK=(132,88,49)
GRAIN=(168,119,64)
IRON=(65,70,69)
STEEL=(125,139,137)
BRONZE=(155,104,54)
BRASS=(209,153,67)
LIP=(237,193,106)
TEAL=(67,126,125)
VERDIGRIS=(115,166,148)
FROST=(150,202,214)
ICE=(212,233,233)
ASH=(95,79,77)
COAL=(66,58,56)
EMBER=(220,102,51)
HONEY=(224,166,72)
WAX=(246,210,135)
PAPER=(205,184,147)
BONE=(221,207,178)
INK=(72,66,91)
VIOLET=(135,120,158)

def rim(m,x,y,z,w,d,h,color,lining):
    """Square bands with clipped corners, a hollow center and an inner lip."""
    for iy in range(d):
        for ix in range(w):
            edge=min(ix,iy,w-1-ix,d-1-iy)
            corners=min(ix,w-1-ix)+min(iy,d-1-iy)
            if corners<2 or edge>2:continue
            m.box(x+ix,y+iy,z,1,1,h,lining if edge==2 else color)

def mason():
    m=Cub(15,12,12);rim(m,1,1,2,13,10,4,LEATHER,OAK)
    m.box(1,6,4,13,3,3,BRONZE)
    for x,y,h in ((1,4,6),(6,5,7),(11,6,5)):
        m.box(x,y,5,3,4,2,IRON)
        for r in range(h):
            m.box(x+(r>=h-2),y+min(2,r//2),5+r,2 if r<h-2 else 1,2,1,FROST if r<h-2 else ICE)
    return m

def rivet():
    m=Cub(16,14,10);rim(m,1,1,1,14,12,5,LEATHER,OAK)
    m.cross_section(0,5,4,16,8,3,IRON)
    m.cross_section(2,5,7,5,6,2,BRONZE);m.cross_section(9,5,7,5,6,2,BRONZE)
    for x in (3,10):
        m.box(x,6,9,3,3,1,LIP)
        m.box(x-1,12,5,4,2,2,STEEL)
        m.box(x,1,2,2,2,2,BRASS)
    return m

def sill():
    m=Cub(19,15,9);m.cross_section(2,1,0,15,13,2,LEATHER)
    for y in (2,7,11):
        m.cross_section(0,y,1,19,3,2,TEAL)
        m.box(4,y+1,3,11,1,1,VERDIGRIS)
    m.box(8,1,2,3,13,3,OAK)
    for sign in (-1,1):
        for i in range(6):
            x=8+sign*(i+1)
            m.box(x,9-i,3+i//2,2,3,2,BRONZE if i<4 else LIP)
    m.box(8,9,5,3,4,3,IRON);m.box(9,10,8,1,2,1,BRASS)
    return m

def wax_choir():
    m=Cub(19,13,12);m.cross_section(1,1,0,17,11,3,LEATHER)
    for x,y,d,h in ((1,2,7,7),(7,5,8,10),(12,1,6,6)):
        rim(m,x,y,2,d,d,h-2,HONEY,BRONZE)
        rim(m,x,y,h,d,d,1,WAX,HONEY)
        m.box(x+2,y+2,2,d-4,d-4,2,ASH)
    return m

def clinker():
    m=Cub(16,14,13);m.cross_section(1,1,0,14,12,3,COAL)
    for x,y,h in ((1,2,8),(8,4,11)):
        m.box(x,y,2,7,7,h-2,ASH);m.cross_section(x,y,h-1,7,7,2,IRON)
        m.box(x+1,y+1,h+1,5,5,1,EMBER);m.box(x+2,y+2,h+1,3,3,1,COAL)
        m.box(x,y+2,4,1,3,1,BRONZE);m.box(x+6,y+2,4,1,3,1,BRONZE)
    m.box(2,11,2,11,2,2,BRASS)
    return m

def veils():
    m=Cub(18,10,12);m.cross_section(2,2,0,14,6,2,INK)
    m.box(1,3,2,16,3,2,BRONZE)
    for x,y,h in ((1,5,6),(6,3,9),(11,1,8)):
        m.box(x,y,2,5,2,h,PAPER);m.box(x+1,y-1,3,1,1,h-2,VIOLET)
        m.box(x+1,y+2,4,3,1,1,INK);m.box(x+2,y+2,6,2,1,1,INK)
        m.box(x,y,h+1,5,2,1,BONE)
    return m

def lap():
    m=Cub(15,10,15);m.cross_section(1,2,0,13,6,2,LEATHER)
    m.box(6,3,1,3,3,5,STEEL)
    for x in range(15):
        for z in range(3,15):
            r=(x-7)**2+(z-8)**2
            if 19<=r<=40:m.box(x,3,z,1,4,1,STEEL if x<7 else FROST)
            if 10<=r<19:m.box(x,4,z,1,2,1,ICE if x+z>14 else VERDIGRIS)
    m.box(1,4,7,2,2,2,BRASS);m.box(12,4,7,2,2,2,BRASS)
    return m

def turner():
    m=Cub(20,19,11)
    for x in range(m.w):
        for y in range(m.d):
            dx=x-9.5;dy=y-9;radius=math.hypot(dx,dy)
            tooth=math.cos(8*math.atan2(dy,dx))>.28
            if 5.4<radius<=7.2:m.box(x,y,1,1,1,8,BRONZE)
            if 6<radius<8.6 or (tooth and 7.9<=radius<=9.4):
                m.box(x,y,3,1,1,4,BRASS)
                m.box(x,y,7,1,1,1,LIP if tooth or radius<6.6 else BRONZE)
    m.box(3,8,1,14,3,3,IRON)
    for x in (0,16):
        m.box(x,7,4,4,5,3,IRON);m.box(x,8,7,4,3,2,STEEL)
    m.box(8,15,8,4,2,2,TEAL);m.box(9,15,10,2,1,1,VERDIGRIS)
    return m

def inlet():
    m=Cub(14,16,12);m.cross_section(2,1,0,10,10,3,LEATHER)
    for y in range(2,15):
        r=2+max(0,(y-5)//3)
        for x in range(14):
            for z in range(12):
                dist=(x-6.5)**2+(z-5.5)**2
                if (r-1.3)**2<=dist<=r*r:
                    m.box(x,y,z,1,1,1,BRASS if y==14 else VERDIGRIS if y in (6,10) else TEAL)
    m.box(3,2,2,7,5,3,IRON);m.box(4,14,4,1,2,4,LIP);m.box(8,14,4,1,2,4,LIP)
    m.box(3,14,3,1,1,5,BRONZE);m.box(8,14,3,3,1,1,BRASS)
    return m

def auger():
    m=Cub(13,20,9);m.cross_section(2,2,0,9,13,2,LEATHER)
    m.box(5,0,3,3,20,3,OAK);m.box(6,0,4,1,20,1,GRAIN)
    for y in (3,12):
        m.cross_section(1,y,1,11,3,4,IRON)
        m.box(2,y,4,2,3,2,BRONZE);m.box(9,y,4,2,3,2,BRONZE)
    for y in range(19):
        a=y*math.pi/4
        x=round(6+2.5*math.cos(a));z=round(4+2.4*math.sin(a))
        m.box(x,y,z,2,2,2,BRASS if y%8<4 else STEEL)
    return m

def antler():
    m=Cub(19,11,14);m.cross_section(2,3,0,15,6,3,LEATHER)
    m.box(7,2,2,5,5,4,ASH);m.box(8,1,3,3,2,2,EMBER)
    for sign in (-1,1):
        for i in range(8):
            x=8+sign*(1+min(i,5))
            m.box(x,3+i//3,2+i,2,3,3,COAL if i<5 else BRONZE)
            if i in (3,6):
                for j in range(3):m.box(x+sign*j,3-j//2,3+i+j,2,2,2,EMBER if j==2 else ASH)
    return m

def scribe():
    m=Cub(11,10,17);m.cross_section(1,2,1,8,6,3,LEATHER)
    m.box(4,3,0,2,2,13,OAK);m.box(3,2,4,4,4,2,BRONZE)
    for n in range(10):
        x=4+n//3;z=7+n;w=1+min(3,n,9-n)
        m.box(x-w+1,4,z,w,2,1,PAPER if n%3 else BONE)
        m.box(x,3,z,1,2,1,INK)
    m.box(6,4,15,2,1,2,BONE)
    m.box(1,5,1,2,2,2,VIOLET)
    return m

PARTS=(mason,rivet,sill,wax_choir,clinker,veils,lap,turner,inlet,auger,antler,scribe)

def check_carving(model):
    pixels=zip(model.pixels[::3],model.pixels[1::3],model.pixels[2::3])
    blocks={(i%model.w,i//model.w%model.d,i//(model.w*model.d)) for i,p in enumerate(pixels) if any(p)}
    if not blocks:
        raise ValueError("empty tool")
    queue=[blocks.pop()]
    while queue:
        x,y,z=queue.pop()
        for point in ((x-1,y,z),(x+1,y,z),(x,y-1,z),(x,y+1,z),(x,y,z-1),(x,y,z+1)):
            if point in blocks:
                blocks.remove(point)
                queue.append(point)
    if blocks:
        raise ValueError(f"{len(blocks)} disconnected voxels in fitted tool")

def main():
    parser=argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--output",type=Path,default=runtime_path("zz-nova-fieldcraft")/"models")
    parser.add_argument("--check",action="store_true")
    args=parser.parse_args()
    if not args.check:args.output.mkdir(parents=True,exist_ok=True)
    for part in PARTS:
        m=part();check_carving(m)
        raw=struct.pack("<iii", m.w,m.d,m.h)+m.pixels
        p=args.output/("z"*75+"-lower-court-"+part.__name__.replace("_","-")+".cub")
        if args.check:
            if p.read_bytes()!=raw:raise SystemExit(f"{p.name} differs from its original sculpture")
        else:p.write_bytes(raw)
    print("Twelve native lower-workings tools reproduce byte for byte.")
if __name__=="__main__":main()
