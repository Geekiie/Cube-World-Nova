"""Author the ten short one-shot reverberations of the ruined Scar works."""
from array import array
from math import exp, pi, sin
from random import Random
import sys
import wave
from asset_paths import runtime_path

RATE = 24000
TAU = 2 * pi
# onsets in seconds, material modes, decay, noise bandwidth and friction.
# Wharves and lock gates seat against their timbers, while the lens and copper
# rods give substantially different short notes without borrowing combat cues.
WORKS = (
    ("capstan-ratchet", (0,.14,.32,.71), ((134,1),(349,.34),(718,.12)), 9, .09,.18),
    ("wharf-timber", (0,.53,.86), ((79,1),(126,.52),(247,.21)), 6, .041,.82),
    ("aqueduct-drip", (.03,.36,.98), ((491,1),(756,.32),(1013,.12)), 12, .15,.28),
    ("flue-draught", (0,.37,.94), ((98,.29),(165,.37),(321,.08)), 3.2, .021,1.6),
    ("weathered-ribs", (0,.22,.61), ((256,.76),(583,.39),(1127,.15)), 14, .18,.52),
    ("lens-tick", (.01,.41), ((762,.76),(1157,.38),(1589,.20)), 4.3, .10,.07),
    ("pilgrim-bowl", (.02,.46,.89), ((183,.85),(237,.47),(411,.22)), 4.6, .044,.18),
    ("conductor-discharge", (.01,.18,.39,.94), ((413,.38),(846,.28),(1499,.15)), 15, .49,1.12),
    ("gate-tooth", (.01,.37,1.01), ((96,.87),(194,.47),(522,.31)), 6, .096,.48),
    ("vault-embers", (0,.21,.68,1.11), ((126,.28),(380,.21),(849,.13)), 11, .32,1.25),
)


def render(index, design):
    name, taps, modes, decay, bandwidth, friction = design
    rng = Random(86317 + index * 997)
    frames = [0.] * round((taps[-1] + min(1.6, 6 / decay) + .15) * RATE)
    for tap, onset in enumerate(taps):
        onset_frame = round(onset * RATE)
        span = min(len(frames) - onset_frame, round(6 * RATE / decay))
        loudness = (1. if tap == 0 else rng.uniform(.34, .78))
        detune = rng.uniform(.97, 1.035)
        air = 0.
        for n in range(span):
            t = n / RATE
            air += bandwidth * (rng.uniform(-1., 1.) - air)
            pressure = 1 - exp(-t / (.041 if index in (1,3) else .0028))
            tail = exp(-decay * t)
            slide = (1 + .26 * exp(-18*t)) if index == 2 else 1.
            ring = sum(weight * sin(TAU * hz * detune * slide * t) *
                       exp(-t * decay * hz / 3300) for hz, weight in modes)
            grain = air * (1 + .23*sin(44*t)) if index in (1,3) else air * exp(-.6*decay*t)
            frames[onset_frame+n] += loudness * pressure * tail * (ring + grain * friction * 2.4)
    direct = frames[:]
    for delay, gain in ((.039,.17),(.097,.091),(.143,.044)):
        start = round(RATE * delay)
        for n in range(start,len(frames)):
            frames[n] += gain * direct[n - start]
    peak = 24800 / max(abs(x) for x in frames)
    pcm = array("h",(round(peak*x*min(1,i/115,(len(frames)-1-i)/180))
                     for i,x in enumerate(frames)))
    if sys.byteorder != "little":
        pcm.byteswap()
    return "scar-"+name+".wav",pcm


if __name__ == "__main__":
    dest = runtime_path("wollay-quests") / "assets/db/data2.db"
    dest.mkdir(parents=True,exist_ok=True)
    for index, design in enumerate(WORKS):
        name, pcm = render(index, design)
        with wave.open(str(dest / name),"wb") as output:
            output.setparams((1,2,RATE,0,"NONE","not compressed"))
            output.writeframes(pcm.tobytes())
