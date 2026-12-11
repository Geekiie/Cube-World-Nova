"""Rebuild the folded mountain wyrm's jointed basalt hide in Alpha CUB units."""
from math import sqrt
from asset_paths import runtime_path
from grove_models import Cub

SHADE=(48,45,59)
SLATE=(73,69,85)
PLATE=(92,85,100)
RIM=(120,111,119)
BELLY=(111,96,103)
BONE=(162,146,133)
TIP=(201,177,145)
GOLD=(237,170,72)
PUPIL=(53,40,46)


def sections(canvas, rows, belly=False):
    """Transverse slices run from the back of each joint toward its nose."""
    mid=(canvas.w-1)/2
    for first,last in zip(rows,rows[1:]):
        for y in range(first[0],last[0]+1):
            f=(y-first[0])/(last[0]-first[0])
            width,bottom,top=[a+(b-a)*f for a,b in zip(first[1:],last[1:])]
            for z in range(round(bottom),round(top)+1):
                normal=(2*z-top-bottom)/(top-bottom+1)
                side=width*sqrt(max(.04,1-normal*normal))
                for x in range(canvas.w):
                    if abs(x-mid)>side:continue
                    tint=SLATE
                    if normal<-.28:tint=BELLY if belly else SHADE
                    elif normal>.54:tint=PLATE
                    elif abs(x-mid)>side-1.1 and (y//4+z//3)%3==0:tint=PLATE
                    canvas.box(x,y,z,1,1,1,tint)


def skull():
    m=Cub(16,38,18)
    sections(m,[(0,2.4,5,10),(7,3.6,4,10),(14,5.0,4,12),(20,7.4,3,13),
                (24,6.8,3,12),(28,4.8,3,9),(34,4.6,3,8),(37,3.3,4,7)],True)
    # A flat brow hoods each warm eye. Leave a narrow split between the jaws.
    for x,u,sign in ((1,2,1),(13,12,-1)):
        m.box(x,20,9,2,5,2,PLATE)
        m.box(x,22,8,2,3,1,GOLD)
        m.box(x,23,8,1,1,1,PUPIL)
        for j in range(7):
            bx=u+(j//4)*sign
            m.box(bx,17-j,11+j//2,2,3,2,BONE if j<5 else TIP)
        m.box(3 if sign==1 else 11,32,8,2,2,1,SHADE)
        m.box(3 if sign==1 else 12,29,5,1,7,1,SHADE)
        m.box(3 if sign==1 else 12,31,4,1,1,1,TIP)
    m.box(6,17,13,4,4,1,RIM)
    return m


def trunk():
    m=Cub(16,25,16)
    sections(m,[(0,2.8,4,9),(4,5.8,2,10),(10,7.4,1,12),(16,7,1,12),(21,5.2,3,11),
                (24,3.2,4,10)],True)
    for y in (4,9,14,19):
        m.box(7,y,12,2,3,2,PLATE)
        m.box(7,y,14,2,1,2,RIM)
        for x in (3,11):
            m.box(x,y+1,10,2,3,1,PLATE)
    return m


def paw():
    m=Cub(7,10,8)
    m.cross_section(1,1,1,5,6,3,SLATE)
    m.cross_section(1,1,3,5,5,3,PLATE)
    m.box(2,2,6,3,3,2,RIM)
    for x in (1,3,5):
        m.box(x,5,1,1,3,2,SHADE)
        m.box(x,7,1,1,2,1,BONE)
        m.box(x,9,0,1,1,1,TIP)
    return m


def tail():
    m=Cub(10,28,12)
    sections(m,[(0,.9,6,8),(4,1.6,5,8),(11,2.3,4,9),(18,3.6,2,9),(27,4.7,1,10)],True)
    for y,z in ((6,8),(13,9),(20,10)):
        m.box(4,y,z,2,3,1,PLATE)
        m.box(4,y,z+1,2,1,1,RIM)
    return m


if __name__=="__main__":
    out=runtime_path("zz-nova-fieldcraft")/"models"
    for label,part in (("skull",skull),("trunk",trunk),("paw",paw),("tail",tail)):
        part().save(out,"basalt-"+label,"zzzzzzzzzzzzzzzzzzzzzz-")
