"""Voxel bench instruments and samples for the six town survey commissions."""
import math
from fieldcraft_models import cub

PREFIX = "zzzzzzzzzzzzz-"
OAK = (104, 75, 55)
END = (143, 105, 67)
IRON = (89, 96, 99)
BRASS = (183, 146, 83)
EDGE = (221, 183, 105)
BLUE = (79, 139, 169)
PALE = (175, 216, 217)
PAPER = (208, 193, 155)
BLACK = (59, 54, 59)


def shoe(x, y, z, width, depth, color=OAK):
    if z < 2 and abs(x) <= width and abs(y) <= depth:
        return END if (int(x + width) % 5 == 0 and z == 1 and color == OAK) else color


def fork(x, y, z):
    base = shoe(x, y, z, 6, 3)
    if base: return base
    if abs(y) < 2 and abs(x) < 5 and z in (2,3): return BRASS
    if abs(y) < 2 and abs(x) < 1.8 and 3 < z < 7: return IRON
    for direction in (-1, 1):
        offset = abs(x - direction * (2 + (z - 6) * .22))
        reach = 13 if direction == -1 else 15
        if 6 <= z <= reach and offset + abs(y) <= (2 if z < reach-1 else 1):
            if direction == -1 and z == 7 and y <= 0: return BLACK
            return (BLUE if y < 0 else (115,173,185)) if direction == -1 else (PALE if y < 0 else (120,174,188))


def pump(x, y, z):
    base = shoe(x, y, z, 6, 3)
    if base: return base
    if abs(y) < 1.6 and abs(x) <= 1 and 1 <= z <= 9: return IRON
    a = math.atan2(z-8, x); r = math.hypot(x, z-8)
    tooth = abs(math.sin(2*a)) < .29 and not (-.34 < a < .34)
    if abs(y) <= 1.55 and ((3.3 < r <= 5.2) or (4.7 < r < 6.9 and tooth)):
        return EDGE if y < 0 and r>4.7 else BRASS
    if abs(y)<=1.55 and (abs(x) <= .9 or abs(z-8) <= .9) and r<5.1: return BRASS
    if abs(y)<2.8 and r<1.45: return IRON
    if abs(y)<1 and 4.7<x<6 and abs(z-8)<.9: return (113,75,61)


def gauge(x, y, z):
    base=shoe(x,y,z,5,3,(91,99,94))
    if base:return base
    if 2<=z<16 and abs(x)<2.1 and abs(y)<1.7:
        return PAPER if x<.5 and y<0 and 3<z<11 else ((112,150,146) if y<0 else IRON)
    if z in (4,7,10,13) and -.5<x<3.4 and abs(y+1)<1.5:
        return PAPER if z<=10 else BRASS
    if z==16 and abs(x)<2.5 and abs(y)<1.7:return EDGE


def graft(x,y,z):
    base=shoe(x,y,z,7,4)
    if base:return base
    if z<=4 and abs(x)>3 and abs(x)<6.5 and abs(y)<3:return END
    if abs(y) > 2.4:return
    u=(x+1.3)/6.7;v=(z-8)/5.7;rad=math.hypot(u,v)
    branch=math.hypot((x-4.1)/3.1,(z-10.3)/3.4)
    r=min(rad,branch)
    if r>1.06:return
    if r>.86 or y>1:return (100,99,62) if x>=1 else (95,75,56)
    if y<-.5:
        if r < .18:return (113,79,52)
        if .35<r<.48 or .65<r<.74:return (152,109,67)
        if x>2 and z>10 and .75<r<.87:return (133,156,79)
    return (201,160,99)


def cones(x,y,z):
    base=shoe(x,y,z,8,4,(112,76,65))
    if base:return base
    for center,height,bend,color in [(-5,6,2.9,(145,83,65)),(0,9,1.4,(194,122,75)),(5,12,0,(218,172,113))]:
        if 2<=z<=height:
            ratio=(z-2)/(height-2)
            if abs(x-center-bend*ratio*ratio)+abs(y-.8*ratio) <= 2.4-1.5*ratio:
                return (231,169,109) if y<0 and z>height/2 else color


def dial(x,y,z):
    base=shoe(x,y,z,6,3)
    if base:return base
    if 2<=z<=5 and abs(x)<2 and abs(y)<2:return IRON
    u,v=x,z-9;r=math.hypot(u,v)
    if abs(y)<1.8 and (4.9<=r<=6.1 or (2.7<=r<=3.6 and y<.5)):
        return EDGE if abs(u+3)<1 and v>2 else (130,121,134) if r<4 else BRASS
    if abs(y)<1.4 and r<5.8 and (abs(u-.50*v)<.65 or abs(v+.50*u)<.65):return IRON
    if abs(y+1)<1.4 and ((abs(x)<1 and abs(z-9)<1) or (abs(x-5)<1 and abs(z-13)<1)):return PALE


def generate(out=None):
    for name, dims, paint in (
        ("assay-fork",(15,10,16),fork),("pump-cam",(15,10,14),pump),
        ("flood-gauge",(13,9,17),gauge),("graft-round",(17,13,15),graft),
        ("kiln-cones",(17,10,13),cones),("eclipse-dial",(15,10,16),dial)):
        cub(PREFIX+name+".cub",dims,paint,out)


if __name__ == "__main__":
    generate()
