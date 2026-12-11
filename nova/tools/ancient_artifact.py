"""Make the regional fragments and their open, workbench-restored brass instrument."""
import argparse
from pathlib import Path
from asset_paths import runtime_path
from grove_models import Cub

GOLD, BRIGHT, DARK = (179,125,58), (224,170,81), (110,70,39)
BRONZE, IRON, EDGE = (148,90,48), (56,59,66), (95,99,101)
GLASS, LIGHT, DEEP = (63,151,130), (117,203,169), (46,111,108)


def seal(model,x,y,z):
    for h,color in enumerate((DARK,GOLD,BRIGHT)):
        for j in range(-4,5):
            for i in range(-5,6):
                if abs(i)+abs(j)<=7:
                    model.box(x+i,y+j,z+h,1,1,1,color)
    for dx in (-3,2):
        model.box(x+dx,y+3,z+1,2,4,2,BRONZE)
    for dx,dy in ((-2,-2),(-1,-2),(0,-2),(1,-2),(1,-1),(1,0),(0,0),(-2,-1),(-2,0)):
        model.box(x+dx,y+dy,z+2,1,1,1,DARK)


def spindle(model,x,y,z,length):
    model.box(x,y-1,z-1,length,3,3,IRON)
    model.box(x+1,y,z+2,length-2,1,1,EDGE)
    for i in (3,length-5):
        model.box(x+i,y-2,z-2,2,5,5,BRONZE)
        model.box(x+i,y-2,z+2,2,4,1,BRIGHT)


def lens(model,x,y,z):
    for j in range(-4,5):
        for i in range(-4,5):
            if abs(i)+abs(j)>6:
                continue
            rim=max(abs(i),abs(j))==4 or abs(i)+abs(j)==6
            color=GOLD if rim else LIGHT if i+j>=3 else DEEP if i+j<=-3 else GLASS
            model.box(x+i,y-1,z+j,1,3,1,color)
            if not rim and abs(i)+abs(j)<=3:
                model.box(x+i,y-2,z+j,1,1,1,color)


def assembled():
    m=Cub(25,15,25)
    seal(m,12,6,0)
    m.box(11,5,3,3,3,3,BRONZE)
    # A brass yoke with real air around the lens and two axle trunnions.
    for z in range(6,24):
        span=6+min(3,z-6,23-z)
        for dx in range(-span,span+1):
            if z in (6,7,22,23) or abs(dx)>=span-1:
                m.box(12+dx,5,z,1,3,1,BRIGHT if z==23 or dx==-span else GOLD)
    spindle(m,0,6,14,25)
    lens(m,12,4,14)
    for dx in (3,21):
        m.box(dx-1,4,12,3,3,5,GOLD)
        m.box(dx,3,14,1,1,1,BRIGHT)
    m.box(17,3,6,3,3,4,BRONZE)
    m.box(18,2,8,1,1,1,BRIGHT)
    return m


def models():
    a=Cub(13,13,4)
    seal(a,6,5,0)
    b=Cub(15,5,5)
    spindle(b,0,2,2,15)
    c=Cub(9,4,9)
    lens(c,4,2,4)
    return {"seal":a,"spindle":b,"lens":c,"restored-artifact":assembled()}


if __name__=="__main__":
    parser=argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--output",type=Path,default=runtime_path("wollay-items")/"models")
    output=parser.parse_args().output
    output.mkdir(parents=True,exist_ok=True)
    for name,model in models().items():
        model.save(output,name,prefix="")
