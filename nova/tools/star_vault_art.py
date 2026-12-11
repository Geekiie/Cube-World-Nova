"""Carve the two bronze instruments and strike the five notes of the Aurora Vault."""
from math import exp, pi, sin
from pathlib import Path
import argparse

from asset_paths import runtime_path
from field_voices import RATE, write
from grove_models import Cub

PATINA = (72, 119, 112)
BRONZE = (144, 107, 64)
RIM = (202, 158, 87)
GOLD = (237, 201, 124)
PLATE = (68, 80, 85)
NIGHT = (40, 54, 67)
JEWEL = (103, 203, 180)
GLINT = (204, 241, 204)
STARS = [(6, 13), (14, 19), (22, 11), (30, 15), (38, 8)]
PREFIX = 'z'*67+'-meridian-'


def line(cub, a, b, depth, color):
    dx, dz = b[0]-a[0], b[1]-a[1]
    count = max(abs(dx), abs(dz), 1)
    for step in range(count+1):
        x, z = a[0]+round(dx*step/count), a[1]+round(dz*step/count)
        cub.box(x, depth, z, 1, 1, 1, color)


def chart():
    face = Cub(45, 5, 29)
    for z in range(1, 28):
        bevel = max(0, 4-min(z,28-z))
        face.box(bevel, 3, z, 45-2*bevel, 2, 1, BRONZE)
        face.box(bevel+1, 2, z, 43-2*bevel, 1, 1, RIM if z in (1,27) else PATINA)
        if 2 <= z <= 26:
            face.box(bevel+2, 2, z, 41-2*bevel, 1, 1, PLATE if z%7==2 else NIGHT)
    for x, z in ((3,4),(41,4),(3,24),(41,24)):
        face.box(x,1,z,1,2,1,GOLD)
    # The old meridian runs through a polar circle and two sighting marks.
    arc = [(5,9),(8,15),(12,20),(17,23),(23,24),(28,23),(33,20),(37,16),(40,11)]
    for a,b in zip(arc,arc[1:]):
        line(face,a,b,1,BRONZE)
    for x in range(7,39,3):
        face.box(x,1,4,1,1,1+(x%2),RIM)
    for a,b in zip(STARS,STARS[1:]):
        line(face,a,b,1,GOLD)
    for x,z in STARS:
        face.box(x-1,1,z-1,3,1,3,BRONZE)
        face.box(x-1,0,z,3,1,1,JEWEL)
        face.box(x,0,z-1,1,1,3,JEWEL)
        face.box(x,0,z,1,1,1,GLINT)
    return face


def lintel():
    face = Cub(45,5,11)
    for x in range(45):
        edge=min(x,44-x)
        bottom=max(0,3-edge)
        top=min(10,5+edge//2)
        face.box(x,2,bottom,1,3,top-bottom+1,PATINA)
        face.box(x,1,top,1,2,1,RIM)
        face.box(x,1,bottom,1,2,1,BRONZE)
    for x in (4,8,12,16,28,32,36,40):
        h=2+min(x,44-x)//5
        face.box(x,1,3,1,1,h,BRONZE)
        face.box(x,0,3+h,1,2,1,GOLD)
    # The setting and plumb bob match the acquired Meridian Pendulum.
    for z in range(1,10):
        half=max(0,4-abs(z-5))
        face.box(22-half,1,z,half*2+1,1,1,RIM)
        if half>0:
            face.box(23-half,0,z,half*2-1,1,1,JEWEL if half==4 else BRONZE)
    face.box(22,0,4,1,1,4,GLINT)
    return face


def strike():
    import random
    noise = random.Random(117)
    notes = ((0.,185,.69),(.10,277.18,.40),(.24,369.99,.39),(.43,415.30,.28),(.69,554.37,.30))
    frames=[]
    for i in range(round(2.25*RATE)):
        t=i/RATE
        sample=0.
        for start,freq,gain in notes:
            age=t-start
            if age<0: continue
            env=(1-exp(-age/.009))*exp(-age/.39)
            for multiple,amplitude in ((1.,1.),(2.71,.19),(4.06,.065)):
                sample+=gain*amplitude*env*sin(2*pi*age*freq*multiple)
        frames.append(sample+.045*noise.uniform(-1,1)*(1-exp(-t/.005))*exp(-t/.032))
    write('meridian-vault-chime.wav',frames,.62,((.071,.12),(.133,.06)))


def generate(path):
    path.mkdir(parents=True,exist_ok=True)
    chart().save(path,'chart',PREFIX)
    lintel().save(path,'lintel',PREFIX)


if __name__=='__main__':
    parser=argparse.ArgumentParser()
    parser.add_argument('--models',type=Path,default=runtime_path('zz-nova-fieldcraft')/'models')
    args=parser.parse_args()
    generate(args.models)
    strike()
