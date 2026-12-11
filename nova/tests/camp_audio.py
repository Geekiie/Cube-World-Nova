"""Rebuild, render and measure the production camp phrases without an audio device."""
import array
import argparse
import hashlib
import math
from pathlib import Path
import sys
import tempfile
import wave
sys.dont_write_bytecode=True
root=Path(__file__).resolve().parents[1]
sys.path.insert(0,str(root/'tools'))
from camp_audio import NAMES, RATE, build, read_scores

def check(mods,composed):
    scores=read_scores(composed)
    with tempfile.TemporaryDirectory() as d:
        out=Path(d)
        build(out,out/'phrases',composed)
        for name,count in [('wind',4),('rain',5)]:
            assert len(scores[name])==count
            asset=NAMES[name]
            assert (out/asset).read_bytes()==(mods/'lantern-vale/assets/db/data2.db'/asset).read_bytes()
            phrase=out/'phrases'/(name+'-phrase.wav')
            with wave.open(str(phrase),'rb') as wav:
                assert wav.getframerate()==RATE and wav.getsampwidth()==2 and wav.getnchannels()==1
                samples=array.array('h',wav.readframes(wav.getnframes()))
            peak=max(abs(s) for s in samples)/32768
            rms=math.sqrt(sum(s*s for s in samples)/len(samples))/32768
            silent=sum(v==0 for v in samples)/len(samples)
            assert .015<peak<.2 and .001<rms<.1 and .15<silent<.8
            print(f'{name}: {len(samples)/RATE:.3f} s, {20*math.log10(peak):.1f} dBFS peak, '
                  f'{20*math.log10(rms):.1f} dBFS RMS, {silent:.1%} digital silence, SHA-256 {hashlib.sha256(phrase.read_bytes()).hexdigest()}')
if __name__=='__main__':
    p=argparse.ArgumentParser()
    p.add_argument('--mods',type=Path,default=root/('recipe/mods' if (root/'recipe/mods').is_dir() else 'overrides'))
    p.add_argument('--composed',type=Path,help='materialized engine tree containing the production score header')
    a=p.parse_args();check(a.mods,a.composed)

