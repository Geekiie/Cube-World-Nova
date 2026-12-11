"""Produce the two moving iron castings and their ratchet/water recording for the Living World source."""
import math
import random
import struct
import wave

from asset_paths import runtime_path
from grove_models import Cub

def casting(side,hand):
    depth=7 if hand else 5
    data=Cub(side,depth,side)
    radius=(side-1)/2
    for x in range(side):
        for z in range(side):
            a,b=x-radius,z-radius
            r=math.hypot(a,b)
            if r>radius+.15:continue
            angle=math.atan2(b,a)
            rim=r>radius-(2.3 if hand else 3.2)
            gap=min(abs(math.sin(angle+math.pi*i/(3 if hand else 4)))*r for i in range(3 if hand else 4))
            hub=r<radius*.23
            if not(rim or hub or gap<(1.05 if hand else 1.2)):continue
            # Rust at the joints and a single cast-in counterweight break the
            # rotational symmetry. Both faces carry a worn, raised lip.
            lip=hub or rim
            for y in (range(2,6) if hand else range(0,5)) if lip else (range(3,5) if hand else range(1,4)):
                highlight=y in (2,5) if hand else y in (0,4)
                c=(150,138,101) if hub else (128,145,130) if rim and highlight else (94,109,100) if rim else (119,93,67)
                if rim and a>radius*.48 and -.12*radius<b<.2*radius:c=(158,112,69)
                data.box(x,y,z,1,1,1,c)
    if hand:
        data.box(side-5,0,side//2-1,3,4,3,(164,103,57))
        data.box(side-5,0,side//2,3,1,1,(202,151,88))
    return data

def main():
    models=runtime_path("zz-nova-fieldcraft") / "models"
    audio=runtime_path("lantern-vale") / "assets/db/data2.db"
    models.mkdir(parents=True,exist_ok=True);audio.mkdir(parents=True,exist_ok=True)
    for name,side,hand in [('pump-handwheel',19,True),('pump-flywheel',35,False)]:
        casting(side,hand).save(models,'-'+name,prefix='z'*100)
    rate=22050
    rng=random.Random(14661)
    length=3.05
    pulses=(.04,.23,.47,.70,.91,1.09,1.25,1.41,1.56,1.72,1.92,2.15,2.41)
    low=prev=0.;pcm=bytearray()
    for i in range(int(rate*length)):
        t=i/rate
        n=rng.uniform(-1,1)
        low+=.062*(n-low)
        take=math.exp(-((t-1.87)/.62)**2)
        water=take*(.65*low+.115*(n-prev))*(.9+.1*math.sin(25*t))
        prev=n
        moving=min(t/.18,1.,max(0.,(2.67-t)/.4))
        body=moving*(.035*math.sin(2*math.pi*64*t)+.019*math.sin(2*math.pi*129*t))
        for k,at in enumerate(pulses):
            dt=t-at
            if 0<=dt<.32:
                body+=.18*math.exp(-30*dt)*math.sin(2*math.pi*(212+(k%3)*13)*dt)
                body+=.11*math.exp(-85*dt)*(n+.38*math.sin(2*math.pi*918*dt))
        if t>2.62:
            dt=t-2.62
            body+=.29*math.exp(-14*dt)*(math.sin(2*math.pi*107*dt)+.38*math.sin(2*math.pi*361*dt))
        fade=min(1.,t/.008,(length-t)/.035)
        pcm.extend(struct.pack('<h',round(28600*math.tanh((water+body)*1.65)*fade)))
    with wave.open(str(audio/'reedbed-foundry-pump.wav'),'wb') as f:
        f.setparams((1,2,rate,0,'NONE','not compressed'));f.writeframes(pcm)

if __name__=='__main__':main()
