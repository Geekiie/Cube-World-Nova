"""Carve four existing guild medicines and voice three materials at the end of a drink."""
import math
from pathlib import Path
import random
import struct
import wave

from grove_models import Cub
from travel_cups import VESSELS


def poultice():
    m = Cub(17, 11, 11)
    flax = [(179, 167, 134), (207, 196, 161), (233, 222, 183)]
    nettle = [(64, 81, 44), (112, 138, 65), (165, 175, 77)]
    for x in range(16):
        for y in range(10):
            for z in range(10):
                dy, dz = y-4.5, z-4.5
                radius = math.hypot(dy, dz)
                if radius > 4.75:
                    continue
                spiral = radius-.53*(math.atan2(dz, dy)+math.pi)
                if x in (4, 5, 11) and radius > 3.3:
                    color = nettle[(z+x)%3]
                elif x in (0, 15) and abs(spiral-1.45)<.48:
                    color = (126, 122, 91)
                else:
                    color = flax[(x//3+y//3+z//3)%3]
                m.box(x, y, z, 1, 1, 1, color)
    m.box(9, 7, 7, 4, 2, 2, nettle[0])
    for i in range(4):
        m.box(12+i, 7+i//2, 8+i//2, 1, 2, 1, nettle[1+i%2])
    return m


def cut_layer(m, z, r, color, corners):
    cx, cy = m.w//2, m.d//2
    for dy in range(-r, r+1):
        for dx in range(-r, r+1):
            if abs(dx)+abs(dy) <= 2*r-corners:
                m.box(cx+dx, cy+dy, z, 1, 1, 1, color)


def clearwater():
    m = Cub(13, 13, 15)
    for z, r in enumerate((3,4,5,6,6,6,6,6,6,5,3,2,3,2,2)):
        glass = (74,139,137) if z < 3 else (70,164,172) if z < 9 else (182,217,202)
        if z == 12: glass = (60,107,101)
        if z > 12: glass = (160,120,77)
        cut_layer(m, z, r, glass, max(1, r//2))
    m.box(3, 12, 5, 7, 1, 3, (215,209,176))
    for x in (4, 8):
        m.box(x,12,5+(x==4),2,1,1,(114,110,89))
    m.box(3,11,8,1,1,2,(206,241,227))
    return m


def firekeepers():
    m = Cub(15, 15, 17)
    radii = (3,4,5,6,6,6,6,6,6,6,5,4,3,4,4,3,2)
    for z,r in enumerate(radii):
        color = ((110,65,43) if z < 3 else (183,99,44) if z<9 else
                 (207,139,58) if z<12 else (62,62,55) if z<15 else (159,103,48))
        cut_layer(m,z,r,color,max(1,r-1))
    m.box(6,13,6,3,1,5,(144,70,37))
    m.box(7,14,7,1,1,2,(234,163,65))
    for x,y in ((5,10),(9,10),(4,8),(10,8)):
        m.box(x,y,12,1,1,3,(95,93,77))
    return m


def oracles():
    m = Cub(11, 11, 21)
    cane, pale = (155,117,65), (200,164,97)
    for z,r in enumerate((2,3,3,3,3,3,3,3,3,3,3,3,3,3,3,2,1,2,2,1,1)):
        color = (104,74,123) if z<10 else (144,94,151) if z<16 else (197,161,168)
        if z>=19: color=cane
        cut_layer(m,z,r,color,1)
    for x,y in ((1,5),(9,5),(5,1),(5,9)):
        m.box(x,y,2,1,1,13,pale)
        m.box(x,y,7,1,1,2,cane)
    for z in (3,4,12):
        for i in range(2,9):
            m.box(i,1+abs(i-5),z,1,1,1,cane)
            m.box(i,9-abs(i-5),z,1,1,1,cane)
    return m


MODELS = {"nettle-poultice":poultice, "clearwater-tonic":clearwater,
          "firekeepers-cordial":firekeepers, "oracles-tisane":oracles, **VESSELS}


def voice(path, kind):
    rate=44100
    duration={"cork":.40,"linen":.51,"cup":.60}[kind]
    rng=random.Random(424+len(kind))
    buf=bytearray()
    breeze=last=0.
    for i in range(round(duration*rate)):
        t=i/rate
        white=rng.uniform(-1,1)
        breeze=.83*breeze+.17*white
        high=white-last
        last=white
        if kind=="cork":
            tap=max(0,t-.075)
            sample=(.57*math.sin(2*math.pi*(121*t+95*t*t))*math.exp(-t/.035)
                    +.22*high*math.exp(-t/.016)
                    +(.21*math.sin(2*math.pi*880*tap)+.11*math.sin(2*math.pi*1342*tap))*math.exp(-tap/.07)*(t>.075))
        elif kind=="linen":
            contact=sum(a*math.exp(-((t-on)/spread)**2) for a,on,spread in ((1,.08,.035),(.7,.2,.05),(.48,.36,.047)))
            sample=contact*(.77*breeze+.085*high)+.10*math.sin(2*math.pi*142*t)*math.exp(-((t-.38)/.032)**2)
        else:
            drip=max(0,t-.16)
            sample=(.38*math.sin(2*math.pi*448*t)+.19*math.sin(2*math.pi*1090*t))*math.exp(-t/.074)
            sample+=.28*math.sin(2*math.pi*(240*drip+620*drip*drip))*math.exp(-drip/.10)*(t>.16)
            sample+=.27*breeze*math.exp(-((t-.28)/.12)**2)
        shape=min(1.,t/.002,(duration-t)/.018)
        buf.extend(struct.pack("<h",round(28000*max(-1.,min(1.,sample))*shape)))
    with wave.open(str(path),"wb") as f:
        f.setparams((1,2,rate,0,"NONE","not compressed"))
        f.writeframes(buf)


if __name__=="__main__":
    root=Path(__file__).resolve().parents[1]
    for name,carve in MODELS.items():
        carve().save(root/"overrides/wollay-items/models",name,prefix="")
    for kind in ("cork","linen","cup"):
        voice(root/f"overrides/wollay-quests/assets/db/data2.db/herbalist-{kind}.wav",kind)
