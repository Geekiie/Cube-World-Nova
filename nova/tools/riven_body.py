"""The Varlon sandstone ridge, fitted to the five existing animated sockets."""
from math import sqrt
from grove_models import Cub

SHALE=(81,85,72)
STONE=(112,113,94)
BREAK=(142,139,113)
SOD=(99,132,69)
MOSS=(122,147,79)
TOP=(144,157,89)
FOSSIL=(186,171,133)
ROOT=(119,83,53)


def shoulder_line(x,y):
    return min(((x-10)/13)**2+((y-16)/19)**2,
               ((x-16)/10)**2+((y-22)/11)**2,
               ((x-9)/9)**2+((y-7)/11)**2)


def country():
    m=Cub(26,36,21)
    def crown(x,y):
        distance=shoulder_line(x,y)
        if distance>=1: return -1
        ridge=max(0,1-((x-9)/7)**2-((y-17)/15)**2)
        bench=max(0,1-((x-15)/8)**2-((y-24)/9)**2)
        return 7+int(5.5*sqrt(1-distance)+7.8*ridge+1.4*bench)
    for y in range(m.d):
        for x in range(m.w):
            high=crown(x,y)
            if high<0:continue
            low=max(0,4+int(3*shoulder_line(x,y))-(x//4+y//6)%2)
            for z in range(low,high+1):
                layer=(x//5+y//6+z//2)%6
                color=SHALE if z<low+2 else BREAK if layer==3 else STONE
                if z>=high-1 and (y//4+x//4)%8!=2:color=MOSS if layer==4 else SOD
                if z==high and (x//4+2*(y//7))%7==0:color=TOP
                if z==high-2 and (x//3+2*y//5)%7<2:color=ROOT
                m.box(x,y,z,1,1,1,color)
    # The same exposed shoulder carries the broken spiral in the sleeping turf.
    for y,row in enumerate((" XXX ","X   X","X XX ","X X  "," XXX "),19):
        for x,c in enumerate(row,3):
            if c!=" ":m.box(x,y,crown(x,y),1,1,1,FOSSIL)
    for z,row in enumerate((" XXX ","X   X","X XX ","X X  "," XXX "),7):
        for y,mark in enumerate(row,16):
            if mark==" ":continue
            for x in range(m.w):
                i=3*(x+m.w*(y+m.d*z))
                if any(m.pixels[i:i+3]):
                    m.box(max(0,x-1),y,z,2,1,1,FOSSIL);break
    return m


def brow():
    m=Cub(16,16,13)
    m.cross_section(3,0,2,10,10,7,SHALE)
    m.cross_section(1,4,1,14,10,4,BREAK)
    m.cross_section(0,3,5,16,12,6,STONE)
    m.box(1,14,6,14,1,3,SHALE)
    for x in (2,10):
        m.box(x,14,6,3,1,2,(56,61,45))
        m.box(x+1,14,7,1,1,1,(188,192,112))
    m.cross_section(0,3,9,16,13,2,SOD)
    m.cross_section(2,3,11,12,11,1,MOSS)
    m.cross_section(3,4,12,8,8,1,TOP)
    m.box(3,13,2,10,2,1,SHALE)
    m.box(10,13,3,3,2,1,BREAK)
    for x,y in ((1,6),(14,7),(4,1)):
        m.box(x,y,7,1,4,2,ROOT)
    return m


def foot(front):
    m=Cub(10,13,10)
    for z in range(10):
        if z<3:m.cross_section(0,1,z,10,12,1,BREAK if z==1 else STONE)
        elif z<7:m.cross_section(1,1,z,8,10,1,STONE if z<5 else SHALE)
        else:m.cross_section(2,1,z,6,8,1,SOD if front else STONE)
    for x in (1,4,7):
        m.box(x,10,0,2,3,2,(158,143,106))
        if front:m.box(x,8,2,1,3,1,SHALE)
    return m


def arm():
    m=Cub(10,15,11)
    m.cross_section(1,2,0,8,10,5,SHALE)
    m.cross_section(0,1,3,10,12,5,STONE)
    for y in range(1,14):
        left=1+abs(y-7)//4
        for x in range(left,10-left):
            h=7+int(y<8 and 3<=x<=5)
            m.box(x,y,7,1,1,h-6,MOSS if (y//3+x)%4==0 else SOD)
    m.box(1,3,5,2,6,1,ROOT)
    return m


def generate(directory):
    directory.mkdir(parents=True,exist_ok=True)
    for name,part in dict(body=country(),head=brow(),arm=arm(),hand=foot(True),foot=foot(False)).items():
        part.save(directory,name,prefix="zzzzz-riven-")
