"""Synthesize local one-shot Foley for field materials, tackle and camp implements."""
import math
import random
import struct
import wave
from asset_paths import runtime_path

RATE=24000
# Attack times, resonances (Hz), ringing time, impact brightness, noise tail,
# amount of pitch bend, seed. Pairs of transients describe the return stroke.
VOICES={
    'field-split-flint':((0,.047,.13,.215),(810,1760,3257),.044,.38,.042,-.11,1),
    'field-turning-brass':((0,.055,.123,.171),(620,1495,2870),.154,.85,.019,-.018,2),
    'field-displaced-water':((0,.028,.070,.129,.212,.295),(192,620,1120),.087,.28,.135,.55,3),
    'field-root-tear':((0,.037,.065,.110,.148,.233),(230,465,925),.043,.27,.077,-.24,4),
    'field-kiln-chips':((0,.030,.067,.176,.241,.303),(1090,2280,3900),.075,.53,.060,-.06,5),
    'field-vellum-flurry':((0,.067,.115,.204,.258,.359),(780,1460,2650),.021,.09,.090,.13,6),
    'field-rush-snap':((0,.049,.094,.188,.249),(440,1190,2070),.026,.33,.054,-.20,7),
    'field-snow-crust':((0,.022,.058,.109,.184,.285),(300,580,1550),.024,.12,.100,-.25,8),
    'field-sand-scuff':((0,.035,.086,.151,.218,.305),(175,380,1015),.025,.07,.121,-.16,9),
    'field-split-bark':((0,.081,.124,.226),(135,420,752),.087,.33,.069,-.23,10),
    'angling-cork-dip':((0,.085,.134),(460,840,1375),.045,.65,.015,.72,11),
    'angling-cane-ratchet':((0,.032,.069,.109,.160),(650,1500,2600),.023,.62,.016,-.13,12),
    'angling-waxed-line-break':((0,.054,.149),(1285,2530,3740),.034,.5,.025,-.52,13),
    'angling-net-fold':((0,.043,.106,.168),(190,480,880),.038,.13,.065,-.22,14),
    'camp-ladle-and-rim':((0,.061,.242),(435,1143,2025),.135,.71,.022,.011,15),
    'camp-bowl-on-mat':((0,.087,.132),(155,355,806),.064,.49,.059,-.19,16),
    'angling-ice-face':((0,.025,.088,.175,.289,.378),(705,1590,3140),.146,.52,.034,-.09,17),
    'angling-deep-bow-wash':((0,.102,.176,.282,.410,.532),(99,240,521),.138,.17,.242,.23,18)}


def record(name,spec,directory):
    starts,frequencies,ring,metal,noise_decay,bend,seed=spec
    rng=random.Random(seed)
    samples=[0.] * int((starts[-1]+max(ring,noise_decay)*7+.03)*RATE)
    for n,at in enumerate(starts):
        gain=(1.0 if n==0 else (.9-n*.08))*rng.uniform(.76,1.0)
        factor=rng.uniform(.94,1.06); off=int(at*RATE)
        phase=[rng.uniform(0,.4) for f in frequencies]
        low=0.;mid=0.;prev=0.
        for j in range(min(len(samples)-off,int(max(ring,noise_decay)*7*RATE))):
            t=j/RATE
            grain=rng.uniform(-1,1)
            low+=.09*(grain-low);mid+=.46*(grain-mid)
            rough=(mid-low)*2 if seed not in (3,9,16,18) else (low*.8+mid*.2)*2
            if seed in (6,8,9,14):rough*=.5+.5*abs(math.sin((t*24+n*.13)*math.pi))
            if seed in (1,5,17):rough+=.18*(grain-prev)
            prev=grain
            note=0.
            for i,f in enumerate(frequencies):
                phase[i]+=2*math.pi*f*factor*(1+bend*math.exp(-t*28))/RATE
                note+=math.sin(phase[i])*math.exp(-t*(1+i*.34)/ring)/(1+i)
            attack=min(1,t*(320 if seed in (3,6,9,14,18) else 1800))
            samples[off+j]+=gain*attack*(metal*note+(1-metal)*rough*math.exp(-t/noise_decay))
    peak=max(abs(s) for s in samples)
    with wave.open(str(directory/(name+'.wav')),'wb') as f:
        f.setparams((1,2,RATE,0,'NONE','not compressed'))
        f.writeframes(b''.join(struct.pack('<h',round(s/peak*24300)) for s in samples))


def generate(directory):
    directory.mkdir(parents=True,exist_ok=True)
    for name,spec in VOICES.items():record(name,spec,directory)


if __name__=='__main__':
    generate(runtime_path('wollay-quests')/'assets/db/data2.db')
