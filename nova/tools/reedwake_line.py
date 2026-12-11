"""Build the supported cords, woven cloth and reed voice for the Dipper."""
from pathlib import Path
import math, random, struct, wave
from grove_models import Cub

def pennants(stage):
    m=Cub(105,9,33)
    rope=[(123,80,48),(173,123,68),(217,170,99)]
    teal=[(46,93,95),(62,131,127),(91,157,139)]
    gold=[(153,91,43),(196,129,52),(222,163,73)]
    def height(x):return 28-round((8 if stage==1 else 11)*math.sin(math.pi*x/104))
    for x in range(105):
        z=height(x)
        m.box(x,3,z,1,3,2,rope[x//3%3]);m.box(x,4,z+2,1,1,1,rope[2])
    for x in (2,4,6,98,100,102):m.box(x,2,height(x)-1,2,5,4,rope[x%3])
    for k,center in enumerate((17,34,52,70,87)):
        if stage==0 and k>=2 or stage==2 and k<3:continue
        for u in range(-6,7):
            for d in range(1,11+max(0,5-abs(u))):
                if k%3==0: mark=u==0 and d<=10 or abs(u)==abs(d-6) and abs(u)<=4
                elif k%3==1: mark=abs(u)+abs(d-7) in (4,5)
                else: mark=(u in (-3,3) and 4<=d<=9) or abs(u)<=3 and d in (4,9) or u==0 and 6<=d<=8
                color=((238,193,112) if k%2==0 else teal[0]) if mark else (teal if k%2==0 else gold)[(u+7)//4%3]
                m.box(center+u,3+k%2+int(abs(u)>4),height(center+u)-d,1,2,1,color)
    for x in ((11,94) if stage==1 else (10,) if stage==0 else (94,)):
        for k in range(10):m.box(x+k//6,4,height(x)-k-1,2,1,1,teal[1] if k%3 else rope[2])
    return m

def reed(path):
    r=random.Random(416); rate=44100; data=bytearray(); phase=wind=0.
    for i in range(round(.54*rate)):
        t=i/rate; wind=.72*wind+.28*r.uniform(-1,1)
        phase+=2*math.pi*390*(1+.0035*math.sin(2*math.pi*4.7*t)-.014*math.exp(-t/.027))/rate
        env=min(1,t/.055)*(1-.24*min(1,t/.3))*min(1,(.54-t)/.13)
        voice=math.sin(phase)+.38*math.sin(2*phase+.1)+.20*math.sin(3*phase)+.065*math.sin(5*phase)
        s=.46*env*voice+.075*min(1,t/.02)*math.exp(-t/.08)*wind+.022*env*wind
        data.extend(struct.pack("<h",round(s*28000)))
    with wave.open(str(path),"wb") as f:
        f.setnchannels(1);f.setsampwidth(2);f.setframerate(rate);f.writeframes(data)

if __name__=="__main__":
    root=Path(__file__).resolve().parents[1]
    for i,stage in enumerate(("winding","pennants","clearing")):
        pennants(i).save(root/"overrides/wollay-items/models","reedwake-"+stage,prefix="")
    reed(root/"overrides/wollay-quests/assets/db/data2.db/reedwake-reed.wav")
