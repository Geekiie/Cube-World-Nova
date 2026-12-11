"""Carve the two forest visitors on their native joints and render their short calls."""
from array import array
import math
import random
import wave

from asset_paths import runtime_path
from grove_models import Cub

BASE = "zzzzzzzzzzzzzzzzzzzzzzzzz-roost-"
FERN, MOSS, CREAM, AMBER = (87,107,86), (126,143,109), (217,205,164), (228,174,84)
BARK, EYE, SOLE = (116,87,65), (245,214,136), (68,68,61)
PLUM, BRIAR, DUSK, DUST, RING = (84,70,93), (118,91,115), (146,118,137), (186,161,168), (217,182,120)

def ellipsoid(m, center, radii, color):
    for z in range(m.h):
        for y in range(m.d):
            for x in range(m.w):
                if sum(((v-c)/r)**2 for v,c,r in zip((x,y,z),center,radii)) <= 1:
                    m.box(x,y,z,1,1,1,color)

def line(m, a, b, color, width=1):
    steps=max(abs(x-y) for x,y in zip(a,b))
    for step in range(steps+1):
        x,y,z=(round(first+(last-first)*step/max(1,steps)) for first,last in zip(a,b))
        m.box(x,y,z,width,1,1,color)

def hart():
    body = Cub(11,18,11)
    ellipsoid(body,(5,8,5.6),(5.2,9.1,4.0),FERN)
    ellipsoid(body,(5,10,4.6),(4.4,7.5,3.3),MOSS)
    for y,hi in enumerate((7,8,9,9,9,8,8,9,9,9,8,8,8,8),2):
        body.box(4,y,hi,3,1,1,FERN)
    for x in (1,9):
        for y in (4,7,10):
            body.box(x,y,6+(y%2),1,2,1,CREAM)
    body.box(4,14,3,3,2,3,CREAM)
    head=Cub(17,15,19)
    ellipsoid(head,(8,7,6),(4.2,5.5,5.2),MOSS)
    ellipsoid(head,(8,10,4.2),(3.2,4.5,2.8),CREAM)
    head.box(6,13,5,5,1,2,SOLE)
    for side in (-1,1):
        root=8+side*2
        line(head,(root,5,9),(8+side*5,3,14),BARK,2)
        line(head,(8+side*5,3,14),(8+side*7,4,17),AMBER)
        line(head,(8+side*5,3,13),(8+side*3,3,16),AMBER)
        line(head,(8+side*3,4,11),(8+side*4,7,14),CREAM)
        head.box(8+side*7,4,17,1,1,2,EYE)
        head.box(8+side*4,9,6,1,2,2,SOLE)
        head.box(8+side*4,10,7,1,1,1,EYE)
        line(head,(8+side*3,6,8),(8+side*7,6,10),FERN)
    hoof=Cub(5,6,11)
    ellipsoid(hoof,(2,2.3,7),(2.1,2.6,4.2),MOSS)
    hoof.box(1,2,2,3,2,5,CREAM);hoof.box(0,2,0,2,4,2,SOLE);hoof.box(3,2,0,2,4,2,SOLE)
    tail=Cub(5,8,6);ellipsoid(tail,(2,3,2.5),(2.3,4.1,2.7),CREAM);tail.box(1,4,4,3,3,1,FERN)
    return {"hart-body":body,"hart-head":head,"hart-hoof":hoof,"hart-tail":tail}

def moth():
    body=Cub(8,12,7);ellipsoid(body,(3.5,5.3,3),(2.8,5.8,2.9),BRIAR)
    for y in (2,5,8):body.box(2,y,4,4,1,2,DUST)
    head=Cub(12,8,10);ellipsoid(head,(5.5,3.5,3.4),(3.9,3.7,3.3),DUSK)
    for side in (-1,1):
        x=5 if side<0 else 6
        head.box(x+side*3,5,4,1,2,2,RING)
        line(head,(x+side,4,5),(x+side*4,5,9),DUST)
        line(head,(x+side*2,4,7),(x+side*4,3,8),PLUM)
    # A single independently animated wing socket is mirrored by the bat rig.
    wing=Cub(17,18,3)
    for x in range(17):
        leading=8+int(x*.45)
        trailing=7-int(min(x,6)*.91)+max(0,x-11)//2
        outer=16-max(0,x-12)
        if x==16:trailing+=4
        for y in range(max(1,trailing),min(outer,leading)+1):
            edge=y in (max(1,trailing),min(outer,leading)) or x==16
            color=PLUM if edge else DUST if y>=leading-2 else DUSK
            if x>=3 and (abs(y-(7+(x-3)//4))<1 or abs(y-(13-(x-3)//3))<1):color=BRIAR
            dx=(x-11)/2.7;dy=(y-8)/3.2;r=dx*dx+dy*dy
            if r<1.1:color=RING if r>.42 else PLUM if r>.13 else CREAM
            wing.box(x,y,1,1,1,1,color)
    return {"moth-body":body,"moth-head":head,"moth-wing":wing}

def call(name):
    rate=22050; rng=random.Random(282 if name=="hart" else 285)
    duration=1.82 if name=="hart" else 1.42
    samples=array("h");phase=0.;breath=0.
    for i in range(int(rate*duration)):
        t=i/rate;breath=.64*breath+.36*rng.uniform(-1,1)
        if name=="hart":
            amp=0.; pitch=478.
            for onset,length,hz in ((.07,.47,493.),(.69,.78,420.)):
                if onset<=t<onset+length:
                    a=(t-onset)/length;amp=math.sin(math.pi*a)**.64*(1-.31*a)
                    pitch=hz*(1+.105*math.sin(math.pi*a)-.125*a)+2.2*math.sin(32*t);break
            phase+=math.tau*pitch/rate
            tone=.59*math.sin(phase)+.25*math.sin(phase*2)+.09*math.sin(phase*3.02)+.09*breath
        else:
            a=max(0,min(1,(t-.04)/1.23));amp=math.sin(math.pi*a)**.72
            phase+=math.tau*(118+16*math.sin(t*8))/rate
            envelope=(.5+.5*math.cos(math.tau*(13.2*t+1.3*t*t)))**4
            tone=envelope*(.68*breath+.18*math.sin(phase)+.14*math.sin(3*phase))
        samples.append(round(max(-1,min(1,amp*tone)) * 25000))
    file=runtime_path("lantern-vale")/"assets/db/data2.db"/("lantern-hart-call.wav" if name=="hart" else "briar-moth-wings.wav")
    file.parent.mkdir(parents=True,exist_ok=True)
    with wave.open(str(file),"wb") as f:
        f.setparams((1,2,rate,0,"NONE","not compressed"));f.writeframes(samples.tobytes())

if __name__=="__main__":
    directory=runtime_path("zz-nova-fieldcraft")/"models"
    for name,piece in {**hart(),**moth()}.items():piece.save(directory,name,BASE)
    for voice in ("hart","moth"):call(voice)
