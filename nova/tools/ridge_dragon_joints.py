"""Carve the joint sleeves and paired outer wing fans of the Highland Dragon and Obsidian Wyrm."""
import math
import random
import struct
import wave
from asset_paths import runtime_path
from grove_models import Cub


def joint():
    m = Cub(12, 16, 12)
    for y in range(m.d):
        t = y / (m.d - 1)
        radius = 3.25 + 2.3 * math.sin(math.pi * (.1 + .83 * t))
        for z in range(m.h):
            for x in range(m.w):
                r = math.hypot(x-5.5, (z-5.1)*1.05)
                if r > radius:
                    continue
                level = 128 if z < 4 else 148
                if z >= 7 or (r >= radius-1 and (y//4+x//3) % 3 == 0):
                    level += 15
                m.box(x,y,z,1,1,1,(level,level,level))
    for y in (4,10):
        m.box(4,y,9,4,3,2,(176,175,173))
    return m


def fan(left):
    m = Cub(31, 25, 8)
    outline = [(0,8,19),(2,7,20),(6,5,22),(8,8,22),(12,5,21),(15,1,20),
               (18,7,18),(22,4,16),(24,7,14),(29,6,9),(30,7,8)]
    joints = [(0,19),(6,21),(13,20),(21,16),(30,7)]
    def at(x,y,z,color):
        m.box(m.w-1-x if left else x,y,z,1,1,1,color)
    def arch(x,y):
        return 2 + int(3<=x<=22) + int(3<=x<=12 and y>=12)
    for a,b in zip(outline,outline[1:]):
        for x in range(a[0],b[0]+1):
            t=(x-a[0])/(b[0]-a[0])
            lo=round(a[1]+(b[1]-a[1])*t); hi=round(a[2]+(b[2]-a[2])*t)
            for y in range(lo,hi+1):
                n=((x//4+y//5)%3)*5
                at(x,y,arch(x,y),(110+n,78+n,105+n) if y>lo else (88,67,87))
    def rib(a,b,leading):
        steps=max(abs(a[0]-b[0]),abs(a[1]-b[1]))
        for k in range(steps+1):
            t=k/max(1,steps)
            x=round(a[0]+(b[0]-a[0])*t);y=round(a[1]+(b[1]-a[1])*t)
            z=arch(x,y)
            at(x,y,z,(91,80,84))
            at(x,y,z+1,(155,130,123) if leading else (127,102,106))
    for a,b in zip(joints,joints[1:]):
        rib(a,b,True)
    for a,b in [((2,19),(1,8)),((6,21),(6,5)),((12,20),(15,1)),((17,18),(22,4))]:
        rib(a,b,False)
    at(2,20,5,(185,157,136))
    return m


def downstroke(path):
    rate=22050
    rng=random.Random(446)
    broad=fine=previous=0.0
    frames=bytearray()
    for i in range(int(rate*.73)):
        t=i/rate
        noise=rng.uniform(-1,1)
        broad+=.024*(noise-broad)
        fine+=.19*(noise-fine)
        billow=(1-math.exp(-t/.090))*math.exp(-max(0.,t-.14)/.16)
        crease=math.exp(-((t-.22)/.038)**2)+.36*math.exp(-((t-.34)/.026)**2)
        sample=2.3*broad*billow+.47*(fine-previous)*crease
        sample*=min(1.,t/.024,max(0.,(.73-t)/.10))
        frames.extend(struct.pack("<h",round(max(-.92,min(.92,sample))*32767)))
        previous=fine
    with wave.open(str(path),"wb") as f:
        f.setparams((1,2,rate,0,"NONE","not compressed"))
        f.writeframes(frames)


if __name__ == "__main__":
    out=runtime_path("zzz-nova-motion")/"models"
    for name,mesh in (("47-dragon-joint",joint()),("48-dragon-port-fan",fan(True)),("49-dragon-starboard-fan",fan(False))):
        mesh.save(out,name,"")
    downstroke(runtime_path("lantern-vale")/"assets/db/data2.db/ridge-wing-downstroke.wav")
