"""Rebuild the two original camp instruments. Optionally render the shipped scores offline."""
import argparse
import array
import math
from pathlib import Path
import random
import re
import wave

ROOT=Path(__file__).resolve().parents[1]
RATE=22050
NAMES={'wind':'camp-wind-reed.wav','rain':'camp-rain-string.wav'}

def instrument(name):
    rng=random.Random(1404 if name=='wind' else 2207)
    ms=660 if name=='wind' else 760
    out=array.array('h')
    previous=0.0
    for n in range(RATE*ms//1000):
        t=n/RATE; gate=max(0.,min(1.,(ms/1000-t)/.075))
        previous=.83*previous+.17*rng.uniform(-1,1)
        if name=='wind':
            env=min(1.,t/.075)*max(0.,1-t/.66)**1.38*gate
            phase=2*math.pi*293.6648*t+.021*math.sin(2*math.pi*4.15*t)
            amp=.63*math.sin(phase)+.17*math.sin(2*phase+.2)+.10*math.sin(3*phase)
            amp=env*(amp*(.94+.06*math.sin(2*math.pi*3.2*t))+.08*previous)
        else:
            env=(1-math.exp(-210*t))*gate
            phase=2*math.pi*246.9417*t
            amp=env*(.65*math.exp(-4.3*t)*math.sin(phase)+.29*math.exp(-7.5*t)*math.sin(2*phase+.04)
                     +.12*math.exp(-11*t)*math.sin(3*phase)+.11*math.exp(-40*t)*previous)
        out.append(round(amp*15000))
    return out

def write(path,samples):
    path.parent.mkdir(parents=True,exist_ok=True)
    with wave.open(str(path),'wb') as f:
        f.setparams((1,2,RATE,0,'NONE','not compressed'));f.writeframes(samples.tobytes())

def read_scores(composed=None):
    if composed is not None:
        source=(composed/'include/cube/WollayCampMusic.h').read_text(encoding='utf-8')
    else:
        path=ROOT/'patches/28-camp-music.patch'
        if not path.is_file():
            candidates=list((ROOT/'recipe').rglob('28-camp-music.patch'))
            if len(candidates)!=1:
                raise ValueError('Supply the materialized engine source tree with --composed.')
            path=candidates[0]
        patch=path.read_text(encoding='utf-8')
        source='\n'.join(s[1:] for s in patch.splitlines() if s.startswith('+') and not s.startswith('+++'))
    scores={}
    for name in NAMES:
        text=re.search(r'\b'+name+r'Notes\[\]\s*=\s*\{(.*?)\};',source,re.S)[1]
        scores[name]=[(int(t),float(p),float(g)) for t,p,g in re.findall(r'\{(\d+),([.\d]+)f,([.\d]+)f\}',text)]
    return scores

def render(sample,score):
    notes=array.array('h',[0])*(round(RATE*score[-1][0]/1000)+math.ceil(len(sample)/score[-1][1])+1)
    for start,pitch,gain in score:
        a=round(start*RATE/1000)
        for i in range(int((len(sample)-1)/pitch)):
            cursor=i*pitch;q=int(cursor);mix=cursor-q
            value=(1-mix)*sample[q]+mix*sample[q+1]
            notes[a+i]+=round(value*gain)
    return notes

def build(dest,preview=None,composed=None):
    scores=read_scores(composed) if preview else {}
    for name,file in NAMES.items():
        sample=instrument(name);write(dest/file,sample)
        if preview:
            score=scores[name]
            write(preview/(name+'-phrase.wav'),render(sample,score))

if __name__=='__main__':
    p=argparse.ArgumentParser()
    mods=ROOT/('recipe/mods' if (ROOT/'recipe/mods').is_dir() else 'overrides')
    p.add_argument('--out',type=Path,default=mods/'lantern-vale/assets/db/data2.db')
    p.add_argument('--render',type=Path,help='optional directory for offline WAV renderings of both scores')
    p.add_argument('--composed',type=Path,help='materialized engine tree containing the production score header')
    a=p.parse_args();build(a.out,a.render,a.composed)

