"""Write the four original mono chamber cues as ordinary PCM WAV assets."""
import argparse
from array import array
import math
from pathlib import Path
import random
import sys
import wave

RATE=44100
TAU=math.tau

def tone(t,f,decay,attack=.004):
    if t<0:return 0.0
    return -math.expm1(-t/attack)*math.exp(-decay*t)*math.sin(TAU*f*t)

def drop(t,f,depth):
    if t<0:return 0.0
    phase=TAU*(f*t+depth*.024*(-math.expm1(-t/.024)))
    env=-math.expm1(-t/.003)*math.exp(-17*t)
    return env*(math.sin(phase)+.25*math.sin(phase*2.16))

def bloom(t,on,width):
    q=(t-on)/width
    if q<0 or q>1:return 0.0
    return math.sin(math.pi*q)**2

def render(name,seconds,seed):
    rng=random.Random(seed)
    frames=[];slow=mid=fast=0.0
    for i in range(round(seconds*RATE)):
        t=i/RATE;noise=rng.uniform(-1,1)
        slow+=.024*(noise-slow);mid+=.13*(noise-mid);fast+=.35*(noise-fast)
        grain=mid-slow;hiss=fast-mid
        if name=='under-cap-drops':
            # A heavy drop hits the soft cap below. The smaller second bead catches the rim.
            v=drop(t-.041,340,140)+.32*tone(t-.043,723,12)+.17*grain*bloom(t,.036,.13)
            v+=.58*drop(t-.307,483,165)+.18*tone(t-.310,866,13)+.12*drop(t-.526,715,190)
        elif name=='facet-answer':
            # A rough, struck face and two independently decaying inharmonic modes.
            v=.8*tone(t-.025,1285,3.1)+.38*tone(t-.025,2011,4.9)+.47*tone(t-.027,813,3.7)
            v+=.12*hiss*bloom(t,.018,.105)+.36*tone(t-.176,1517,3.5)+.10*tone(t-.178,2579,6.1)
        elif name=='limestone-bank-lap':
            # A small sheet of water draws out over gravel, then returns with a few bubbles.
            v=(1.8*grain+.46*hiss+.5*slow)*(bloom(t,0,.66)+.72*bloom(t,.66,.76))
            v+=.4*drop(t-.170,395,180)+.24*drop(t-.268,670,250)+.26*drop(t-.942,454,210)
            v+=.22*drop(t-1.061,772,240)+.11*drop(t-1.200,565,140)
        else:
            # Water falling on a stationary iron bearing. Operating its wheel has a separate stroke.
            v=.72*tone(t-.026,407,7)+.42*tone(t-.026,918,8,.002)+.18*tone(t-.028,1511,12)
            v+=.58*grain*bloom(t,.018,.075)+.25*tone(t-.133,621,10)
            v+=.31*tone(t-.462,358,7.8)+.17*tone(t-.464,1057,10)+.19*grain*bloom(t,.450,.095)
        v*=min(1.,t/.009,(seconds-t)/.075)
        frames.append(v)
    # Leave headroom for combat and preserve natural transients. Integrate the
    # audible body of each cue independently, keeping the short metallic tail.
    sq=sum(x*x for x in frames)/len(frames)
    gain=min(.13/math.sqrt(sq),.64/max(map(abs,frames)))
    pcm=array('h',(round(max(-1.,min(1.,x*gain))*32767) for x in frames))
    if sys.byteorder!='little':pcm.byteswap()
    return pcm

def main():
    arg=argparse.ArgumentParser(description=__doc__)
    arg.add_argument('output',type=Path)
    dest=arg.parse_args().output;dest.mkdir(parents=True,exist_ok=True)
    for name,seconds,seed in [('under-cap-drops',.89,51744),('facet-answer',1.32,87119),
                              ('limestone-bank-lap',1.53,30403),('still-bearing-drip',1.12,8299)]:
        with wave.open(str(dest/(name+'.wav')),'wb') as f:
            f.setparams((1,2,RATE,0,'NONE','not compressed'))
            f.writeframes(render(name,seconds,seed).tobytes())

if __name__=='__main__':main()
