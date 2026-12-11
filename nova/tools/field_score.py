"""Render the seven original travel themes and their alternate endings."""
import argparse
from array import array
from math import exp, pi, sin, tanh
from pathlib import Path
from random import Random
import shutil
import struct
import subprocess
import tempfile
import wave
from asset_paths import runtime_path

RATE = 24000
TAU = 2 * pi
# All seven melodies use a shared D/A cadence. Each pair changes its final phrase.
# Notes are semitones above low D. A dash is a rest in the six-eighth-note measure.
SCORES = {
    "meadow": (.29, "reed", (12, None, 14, 19, 16, None, 14, 12, None, 9, None, 12), (7, None, 12, 14, None, 16, 19, None, 14, 12, None, None)),
    "hearth": (.26, "pluck", (12, 16, 19, None, 21, 19, 16, None, 14, 9, 12, None), (16, 19, None, 21, 24, 21, 19, 16, 14, None, 12, None)),
    "water": (.36, "glass", (12, None, None, 19, 16, None, 14, None, 9, None, 12, None), (19, None, 16, None, 14, 12, None, 7, None, 12, None, None)),
    "hollow": (.41, "stone", (0, None, None, 7, None, 10, None, 7, None, 2, None, 0), (7, None, None, 10, None, 12, None, 5, None, 2, None, 0)),
    "rain": (.31, "mute", (17, None, 15, 12, None, 10, 7, 10, None, 5, 2, None), (19, 17, None, 15, 12, None, 10, None, 7, 5, 2, None)),
    "peril": (.21, "bow", (0, None, 7, 3, 2, None, 0, None, 10, 7, 3, 2), (0, 7, None, 10, 3, 2, 0, None, 2, 3, None, 0)),
    "wonder": (.39, "glass", (12, None, 19, None, 23, 26, None, 28, 23, None, 19, 24), (19, None, 23, None, 26, 28, None, 31, 26, 23, None, 24)),
}

def tone(frequency, seconds, timbre, rng):
    n = round(seconds * RATE)
    result = array("f")
    period = max(3, round(RATE / frequency))
    string = [rng.uniform(-.65, .65) for _ in range(period)]
    phase = air = 0.
    for i in range(n):
        t = i / RATE
        phase += TAU * frequency / RATE * (1 + .0018 * sin(t * TAU * 4.5))
        air = .84 * air + .16 * rng.uniform(-1, 1)
        edge = min(1., (n-i)/(RATE*.07))
        if timbre in ("pluck", "mute"):
            j = i % period
            x = string[j]
            string[j] = (.496 if timbre == "pluck" else .484) * (x + string[(j+1) % period])
            envelope = (1-exp(-t/.003)) * exp(-t/(.58 if timbre == "pluck" else .36))
            value = (1.7*x + .36*sin(phase) + .11*exp(-8*t)*sin(2*phase)) * envelope
        elif timbre in ("glass", "stone"):
            decay = .83 if timbre == "glass" else .55
            value = (sin(phase)*exp(-t/decay) + .50*sin(phase*2.72)*exp(-3.4*t) +
                     .24*sin(phase*4.16)*exp(-6*t) + air*.15*exp(-38*t)) * (1-exp(-t/.012))
        elif timbre == "bow":
            value = (sin(phase)+.29*sin(2*phase)+.19*sin(3*phase)+.08*sin(5*phase)+.11*air) * (1-exp(-t/.055))*exp(-2.5*t)
        else:
            value = (sin(phase)+.24*sin(2*phase)+.14*sin(3*phase)+.05*sin(5*phase)+.18*air) * (1-exp(-t/.075))*exp(-1.65*t)
        result.append(value*edge)
    return result

def phrase(theme, variation):
    pulse, instrument, first, second = SCORES[theme]
    notes = (first, second)[variation]
    rng = Random(94820 + list(SCORES).index(theme)*29 + variation)
    length = int((pulse*12 + 2.35) * RATE)
    l, r = array("f",[0.])*length, array("f",[0.])*length
    def add(at, pitch, duration, family, strength, pan):
        sound=tone(146.8324*2**(pitch/12),duration,family,rng)
        # A different room response for quarry stone, damp river air and hearth timber.
        reflections = ((0.,1.,pan),(.067,.13,-pan),(.149,.085,.56),(.293,.055,-.64))
        if theme in ("hollow","wonder"):
            reflections += ((.43,.105,.53),(.68,.064,-.7),(.96,.042,.32))
        for delay, gain, placed in reflections:
            start=int((at+delay)*RATE)
            left, right=strength*gain*(1-placed*.45), strength*gain*(1+placed*.45)
            for i,x in enumerate(sound[:max(0,length-start)]):
                l[start+i]+=x*left; r[start+i]+=x*right
    for beat, step in enumerate(notes):
        if step is None: continue
        duration=pulse*(3.0 if beat==11 or beat+1<12 and notes[beat+1] is None else 1.62)
        add(.07+beat*pulse,step,duration,instrument,(.16 if instrument=="glass" else .24)*rng.uniform(.80,1.02),-.12+.05*(beat%5))
    # Low bourdon and answering strings leave the principal melody room.
    for beat, note in ((0,-12),(4,-5),(8,-9 if theme in ("rain","peril","hollow") else -8),(10,-5)):
        add(.04+beat*pulse,note,pulse*(4 if beat==0 else 2.3),"bow" if theme=="peril" else "pluck",.105,-.30)
    if theme in ("hearth","meadow","wonder"):
        for beat,note in ((2,7),(7,9 if theme!="wonder" else 14),(10,7)):
            add(.11+beat*pulse,note,pulse*2.3,"pluck" if theme!="hearth" else "reed",.07,.43)
    if theme=="peril":
        for beat in (0,2,3,6,8,9,11):
            at=int((.06+beat*pulse)*RATE)
            for j in range(int(.25*RATE)):
                t=j/RATE;v=.16*sin(TAU*(52*t + .68*(1-exp(-35*t))))*exp(-18*t)
                l[at+j]+=v;r[at+j]+=v
    pcm=array('h')
    for i,(left,right) in enumerate(zip(l,r)):
        # Short quiet tail ensures the next measured phrase never cuts off a note.
        taper=min(1.,(length-i)/(.18*RATE))
        pcm.extend((round(20700*tanh(left)*taper),round(20700*tanh(right)*taper)))
    return pcm

def stable_pages(content, serial):
    # Ogg assigns a random bitstream serial. Normalize it and the affected page
    # checksums while retaining the encoder's actual Vorbis headers and packets.
    data=bytearray(content);offset=0;table=[]
    for index in range(256):
        v=index<<24
        for _ in range(8):v=((v<<1)^(0x04c11db7 if v&0x80000000 else 0))&0xffffffff
        table.append(v)
    while offset<len(data):
        if data[offset:offset+4]!=b'OggS':raise ValueError("Incomplete Vorbis page")
        count=data[offset+26];end=offset+27+count+sum(data[offset+27:offset+27+count])
        struct.pack_into('<I',data,offset+14,serial)
        data[offset+22:offset+26]=bytes(4);check=0
        for char in data[offset:end]:check=((check<<8)&0xffffffff)^table[(check>>24)^char]
        struct.pack_into('<I',data,offset+22,check);offset=end
    return bytes(data)

def main():
    ap=argparse.ArgumentParser(description=__doc__)
    ap.add_argument('--output', type=Path, default=runtime_path('lantern-vale')/'music')
    args=ap.parse_args();args.output.mkdir(parents=True,exist_ok=True)
    encoder=shutil.which('ffmpeg')
    if not encoder:raise SystemExit("FFmpeg with its Vorbis encoder is required to regenerate the shipped pieces.")
    with tempfile.TemporaryDirectory() as tmp:
        wav=Path(tmp)/'music.wav';ogg=Path(tmp)/'music.ogg'
        for i,theme in enumerate(SCORES):
            for variation in range(2):
                with wave.open(str(wav),'wb') as writer:
                    writer.setparams((2,2,RATE,0,'NONE','not compressed'))
                    writer.writeframes(phrase(theme,variation).tobytes())
                subprocess.run([encoder,'-hide_banner','-loglevel','error','-y','-i',str(wav),'-map_metadata','-1','-c:a','libvorbis','-q:a','4',str(ogg)],check=True)
                name=f'{theme}-{"a" if variation==0 else "b"}.ogg'
                (args.output/name).write_bytes(stable_pages(ogg.read_bytes(),0x4e4d0000+i*2+variation))
                print(name,flush=True)
if __name__=='__main__':main()
