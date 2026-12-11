"""Render the five mechanical and natural sounds heard beside the miners' paths."""
from array import array
from math import exp, pi, sin
from random import Random
import sys
import wave

from asset_paths import runtime_path


RATE = 24000
TAU = 2 * pi
VOICES = (
    ("quarry-crystal-face.wav", 1.84),
    ("brass-pump-axle.wav", 2.30),
    ("hollow-root-drops.wav", 2.05),
    ("cinder-gill-spores.wav", 2.16),
    ("vault-chain-creak.wav", 2.48),
)


def impact(t, pitch, decay, modes):
    if t < 0:
        return 0.
    return (1-exp(-t/.003))*sum(gain*exp(-t*decay*(1+ratio*.12))*sin(TAU*pitch*ratio*t)
                                  for ratio, gain in modes)


def voice(kind, seconds):
    rng = Random(3791 + kind)
    samples = []
    low = last = 0.
    for i in range(round(seconds*RATE)):
        t = i/RATE
        low += .074*(rng.uniform(-1,1)-low)
        edge, last = low-last, low
        if kind == 0:  # A pick breaks one facet; smaller flakes land farther away.
            modes = ((1,.55),(1.61,.24),(2.17,.18),(3.29,.07))
            v = impact(t-.08,526,4,modes) + .42*impact(t-.39,812,5,modes) + .20*impact(t-.58,658,7,modes)
        elif kind == 1:  # A loaded axle turns through three uneven iron teeth.
            v = 0.
            for onset, hz in ((.14,153),(.46,165),(.88,137)):
                dt = max(0,t-onset)
                v += impact(t-onset,hz,7,((1,.4),(1.48,.22),(3.8,.13)))
                if 0 < dt < .33:
                    v += sin(pi*dt/.33)**2*(.5*low+.12*sin(TAU*(98*dt+28*dt*dt)))
        elif kind == 2:  # Water collects in a hollow root and falls into its wooden cup.
            v = 0.
            for onset, gain in ((.11,.78),(.40,.2),(1.06,.54)):
                dt = t-onset
                if dt>0:
                    v += gain*exp(-dt*13)*(1-exp(-dt/.002))*sin(TAU*(674*dt+34*(1-exp(-dt/.032))))
                    v += gain*.29*impact(dt,184,5,((1,.7),(2.62,.24)))
        elif kind == 3:  # Dry gills open with a breath and a scattering of spores.
            puff = max(0,min(1,(t-.17)/1.03))
            v = sin(pi*puff)**2*(3.6*low+.9*edge)
            for onset in (.38,.52,.69,.94):
                v += .21*impact(t-onset,270+int(onset*430),28,((1,.7),(1.72,.25)))
        else:  # One suspended stone settles against its chain.
            dt = max(0,min(1,(t-.1)/.87))
            v = sin(pi*dt)**2*(.26*sin(TAU*(112*t+8*sin(TAU*1.4*t)))+.67*low)
            v += impact(t-1.02,116,4,((1,.6),(1.42,.29),(3.18,.16)))
            v += .26*impact(t-1.22,214,7,((1,.58),(2.63,.24)))
        samples.append(v)
    # A small early return gives the stone room an audible boundary.
    dry = samples[:]
    for delay,gain in ((.047,.14),(.113,.061)):
        offset = round(delay*RATE)
        for i in range(offset,len(samples)):
            samples[i] += dry[i-offset]*gain
    gain = 20480/max(abs(x) for x in samples)
    pcm = array("h",(round(gain*x*min(1,i/120,(len(samples)-1-i)/120)) for i,x in enumerate(samples)))
    if sys.byteorder!="little":
        pcm.byteswap()
    return pcm.tobytes()


if __name__ == "__main__":
    dest=runtime_path("wollay-quests")/"assets/db/data2.db"
    for kind,(name,seconds) in enumerate(VOICES):
        output=dest/name
        pcm=voice(kind,seconds)
        if "--check" in sys.argv:
            with wave.open(str(output),"rb") as audio:
                assert (audio.getnchannels(),audio.getsampwidth(),audio.getframerate())==(1,2,RATE)
                assert audio.readframes(audio.getnframes())==pcm
        else:
            dest.mkdir(parents=True,exist_ok=True)
            with wave.open(str(output),"wb") as audio:
                audio.setparams((1,2,RATE,0,"NONE","not compressed"))
                audio.writeframes(pcm)
        print(f"{name} {seconds:.2f}s")
