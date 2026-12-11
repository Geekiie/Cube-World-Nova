"""Generate articulated travel models and an original low-health cue."""
import argparse
import math
from pathlib import Path
from asset_paths import runtime_path
import struct
import wave
from grove_models import Cub

IRON=(105,113,110)
EDGE=(151,157,144)
DARK=(55,64,67)
JOINT=(82,79,67)
BRASS=(175,142,84)
GLASS=(43,72,69)
SCARLET=(178,50,42)
ASH=(167,172,166)
FOLD=(119,131,125)
LINEN=(197,201,188)
VOID=(48,58,57)
EYE=(96,209,139)

def walker():
    from archival_riders import cockpit
    cab=cockpit()
    body=Cub(16,11,20)
    body.cross_section(4,3,0,8,6,4,JOINT)
    body.cross_section(3,1,4,10,8,5,DARK)
    body.cross_section(1,1,9,14,9,9,IRON)
    body.cross_section(2,2,18,12,7,2,EDGE)
    body.box(3,9,10,3,1,3,BRASS);body.box(11,9,10,2,1,2,DARK)
    # The pilot sits above a separate armoured apron. Its scarlet lamp remains
    # visible below the cab sill, which covered the first lamp in profile.
    body.cross_section(4,7,6,8,4,5,IRON)
    body.box(5,9,6,6,2,5,DARK)
    body.box(6,10,7,4,1,3,(192,60,48))
    body.box(7,10,8,2,1,2,(235,71,51))
    for x in (2,5,10,13): body.box(x,0,10,1,2,6,JOINT)
    arm=Cub(14,12,16)
    arm.cross_section(2,2,0,6,7,4,JOINT)
    for z in range(3,16):
        k=(z-3)//2
        arm.cross_section(k,1,z,8,9,1,EDGE if z in (4,13,15) else IRON)
    arm.box(3,0,6,3,2,3,DARK)
    hand=Cub(8,12,8)
    hand.cross_section(1,4,3,6,7,4,JOINT)
    hand.cross_section(0,1,1,8,8,4,IRON)
    for x in (1,3,5): hand.box(x,8,0,1,4,3,DARK)
    foot=Cub(6,9,9)
    foot.cross_section(1,2,3,4,5,6,JOINT)
    foot.cross_section(0,0,0,6,9,3,DARK);foot.box(1,5,2,4,4,2,IRON)
    return dict(cab=cab,chassis=body,armour=arm,gauntlet=hand,tread=foot)

def relief_canopy():
    """A vented, eight-panel parachute with separate shoulder risers."""
    m=Cub(33,27,31)
    panel=((48,51,52),(61,64,63),(51,54,54),(67,68,65))
    cord=(101,91,70)
    for x in range(m.w):
        for y in range(m.d):
            u,v=(x-16)/15.5,(y-13)/12.5
            radius=u*u+v*v
            if radius>1 or radius<.018:
                continue
            phase=(math.atan2(v,u)+math.pi)*4/math.pi
            seam=min(phase%1,1-phase%1)<.042
            ribs=round(1.4*math.sin((phase%1)*math.pi)*radius)
            height=20+round(8.5*math.sqrt(1-radius))+ribs
            shade=(84,85,79) if seam else panel[int(phase)%4]
            if radius<.055:
                shade=(95,94,83)
            m.box(x,y,height,1,1,2,shade)
    for side in (-1,1):
        shoulder=16+4*side
        m.box(shoulder-1,12,0,3,3,2,(92,79,61))
        m.box(shoulder-1,13,2,3,1,1,(155,139,95))
        for ex,ey,ez in ((16+15*side,13,22),(16+12*side,6,23),
                         (16+8*side,23,24),(16+4*side,1,23)):
            for z in range(2,ez+1):
                t=(z-2)/(ez-2)
                x=round(shoulder+(ex-shoulder)*t)
                y=round(13+(ey-13)*t)
                m.box(x,y,z,1,1,1,cord)
    return m


def uniform():
    helm=Cub(18,16,16)
    helm.cross_section(3,2,10,12,12,3,IRON)
    helm.cross_section(4,3,13,10,10,2,EDGE)
    helm.box(3,11,9,12,4,2,DARK)
    helm.box(3,3,6,2,6,5,IRON);helm.box(13,3,6,2,6,5,IRON)
    helm.box(6,2,7,6,2,3,JOINT);helm.box(12,12,11,2,2,2,SCARLET)
    coat=Cub(10,8,10);coat.cross_section(0,0,0,10,8,9,DARK)
    coat.cross_section(1,1,8,8,6,2,JOINT)
    coat.box(1,7,4,8,1,4,IRON);coat.box(0,1,2,10,6,1,BRASS)
    coat.box(2,7,6,2,1,2,SCARLET);coat.box(7,0,1,2,2,5,JOINT)
    return dict(helm=helm,coat=coat)

def crests():
    models={}
    for name,base,light in [('facet',(82,145,160),(164,211,218)),('coal',(78,59,51),(224,120,52)),
                            ('storm',(97,113,138),(162,182,197)),('star',(139,128,156),(232,210,151))]:
        m=Cub(9,7,7)
        if name=='facet':
            for x,y,h in [(2,2,4),(5,3,6),(7,1,3)]:
                m.box(x-1,y,0,2,2,h-1,base);m.box(x,y,h-1,1,1,1,light)
                m.box(x-1,y,1,1,1,max(1,h-2),(108,184,193))
            m.box(2,2,0,4,2,1,(66,112,133))
        elif name=='coal':
            for x,y,h in [(1,2,2),(4,3,4),(6,1,3)]:
                m.box(x,y,0,2,2,h,base);m.box(x+1,y,h-1,1,1,1,light)
            m.box(2,3,1,4,1,1,(186,77,43));m.box(3,2,0,1,2,3,(117,67,53))
            m.box(5,3,4,1,1,1,(242,175,77))
        elif name=='storm':
            m.cross_section(0,1,2,5,4,2,base);m.cross_section(3,2,3,6,4,2,(109,139,158))
            m.box(2,2,4,3,1,1,light);m.box(5,3,5,2,1,1,light)
            m.box(3,2,2,3,1,1,(174,211,231));m.box(4,2,1,1,1,2,(174,211,231))
            m.box(3,2,0,2,1,1,(217,230,232))
        else:
            m=Cub(13,9,11)
            dusk=(72,72,113)
            violet=(113,109,151)
            gold=(226,175,82)
            ivory=(255,234,164)
            # The dark circlet sits on the original green skin. Stepping its
            # slender band around all four sides gives each star a visible root.
            for y,left,right in [(1,4,8),(2,2,10),(3,1,11),(4,1,11),
                                 (5,1,11),(6,2,10),(7,4,8)]:
                if y in (1,7):
                    m.box(left,y,0,right-left+1,1,1,dusk)
                else:
                    m.box(left,y,0,2,1,1,dusk)
                    m.box(right-1,y,0,2,1,1,dusk)
            # The large warm star has points along all three axes, with a
            # raised honey-coloured centre and a small ivory cap on each face.
            m.box(5,3,0,3,3,4,violet)
            m.box(6,4,2,1,1,9,ivory)
            m.box(5,3,4,3,3,4,gold)
            m.cross_section(4,2,5,5,5,2,gold)
            m.box(3,4,6,7,1,1,ivory)
            m.box(6,1,6,1,7,1,ivory)
            m.box(5,3,7,3,3,1,ivory)
            m.box(4,2,2,1,2,1,gold);m.box(8,5,2,1,2,1,gold)
            # Two offset pin-stars bend from the rim, smaller than the pole
            # star and individually visible when viewed from the side.
            for x,y,z in [(1,4,3),(11,5,4)]:
                m.box(x,y,0,1,1,z,violet)
                m.box(x,y,z-1,1,1,4,gold)
                m.box(x-1,y,z,3,1,1,ivory)
                m.box(x,y-1,z,1,3,1,ivory)
        models[name]=m
    return models

def hardware():
    belt=Cub(12,10,2)
    belt.box(1,0,0,10,1,2,JOINT);belt.box(1,9,0,10,1,2,JOINT)
    belt.box(0,1,0,1,8,2,JOINT);belt.box(11,1,0,1,8,2,JOINT)
    belt.box(5,9,0,2,1,2,BRASS)
    dial=Cub(9,9,2)
    dial.cross_section(0,0,0,9,9,1,BRASS)
    dial.cross_section(1,1,1,7,7,1,DARK)
    for x,y in [(4,1),(4,7),(1,4),(7,4)]:dial.box(x,y,1,1,1,1,EDGE)
    needle=Cub(5,5,1)
    needle.box(2,0,0,1,2,1,SCARLET);needle.box(2,2,0,1,3,1,LINEN)
    needle.box(1,1,0,3,1,1,SCARLET)
    return dict(belt=belt,dial=dial,needle=needle)

def pulse(path):
    path.parent.mkdir(parents=True,exist_ok=True)
    rate=22050
    with wave.open(str(path),'wb') as out:
        out.setparams((1,2,rate,0,'NONE','not compressed'))
        samples=[]
        for i in range(int(rate*.44)):
            t=i/rate
            wavelet=0.
            for onset,gain,pitch in [(0.,.50,75.),(.16,.31,64.)]:
                u=t-onset
                if u>=0:wavelet+=gain*(1-math.exp(-u*180))*math.exp(-u*30)*math.sin(2*math.pi*pitch*u)
            samples.append(round(wavelet*18800))
        out.writeframes(struct.pack('<%dh'%len(samples),*samples))

def generate(root):
    models=root/'models';models.mkdir(parents=True,exist_ok=True)
    from archival_riders import shade
    for name,m in {**walker(),**uniform(),**shade(),**crests(),**hardware()}.items():
        (models/('zz-travel-'+name+'.cub')).write_bytes(struct.pack('<iii',m.w,m.d,m.h)+m.pixels)
    relief_canopy().save(models,"parachute",prefix="")
    pulse(root/'assets/db/data2.db/travel-heart.wav')
if __name__=='__main__':
    p=argparse.ArgumentParser();p.add_argument('--out',type=Path,default=runtime_path("wollay-quests"))
    generate(p.parse_args().out)

