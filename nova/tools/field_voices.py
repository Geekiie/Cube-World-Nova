"""Render the woodland bird, ridge dragon and Cloud Whale's field recordings."""
from array import array
from math import exp, pi, sin
from random import Random
import wave

from asset_paths import runtime_path


RATE = 32000
TAU = 2 * pi


def swell(t, duration, attack, release):
    if t < 0 or t >= duration:
        return 0.0
    return (1 - exp(-t / attack)) * (1 - exp(-(duration - t) / release))


def woodland_bird():
    # Three differently slurred notes, with tiny breaths between phrases.
    notes = ((0.04, .105, 3250, 740, .68), (.217, .097, 3810, -930, .54),
             (.393, .203, 2930, 980, .71), (.672, .12, 3470, -440, .41))
    frames = [0.] * int(.96 * RATE)
    for onset, duration, start, bend, gain in notes:
        phase = 0.
        for i in range(round(duration * RATE)):
            t = i / RATE
            u = t / duration
            hz = start + bend * sin(u * pi * .83) + 64 * sin(TAU * (18*t + u*u*.3))
            phase += TAU * hz / RATE
            envelope = swell(t, duration, .012, .026) * (.87 + .13 * sin(pi * u))
            frames[round(onset*RATE) + i] += gain * envelope * (sin(phase) + .065*sin(2*phase))
    return frames


def dragon(breath):
    duration = 1.53 if breath else 1.82
    rng = Random(153 if breath else 182)
    noise = color = phase = 0.
    frames = []
    for i in range(round(duration * RATE)):
        t = i/RATE
        u = t/duration
        white = rng.uniform(-1., 1.)
        noise += .12 * (white-noise)
        color += .016 * (noise-color)
        phase += TAU * (201 + 29*sin(pi*u) - 66*u + 3*sin(TAU*7*t)) / RATE
        if breath:
            breath_wave = (.67*noise + .49*color) * (1 + .18*sin(TAU*13*t))
            voice = breath_wave + .029*sin(phase)*(.6+.4*sin(pi*u))
            envelope = swell(t,duration,.14,.27) * (.27+.73*sin(pi*u))
        else:
            reed = sin(phase) + .53*sin(2*phase+.2) + .25*sin(3*phase) + .14*sin(6*phase)
            pulse = .7 + .3*sin(phase*.237+1.6*sin(t*4))**2
            voice = .38*reed*pulse + .63*noise + .11*color
            envelope = swell(t,duration,.08,.22) * (.34+.66*sin(pi*u)**.62)
        frames.append(voice*envelope)
    return frames


def cloud_whale():
    frames = [0.] * (RATE*4)
    # Air-filled resonances bloom above a two-part, slowly bending fundamental.
    for onset,duration,hz,bend,gain in ((.08,1.72,173,69,1.),(1.51,1.95,224,-76,.69)):
        phase=0.
        for i in range(int(duration*RATE)):
            t=i/RATE
            u=t/duration
            phase+=TAU*(hz+bend*(.5-.5*sin(pi/2+u*pi))+2.6*sin(TAU*3.35*t))/RATE
            voice = sin(phase) + .27*sin(2*phase+.12) + (.12+.15*sin(pi*u))*sin(3*phase+.42) + .065*sin(5*phase)
            frames[round(onset*RATE)+i] += gain*voice*swell(t,duration,.23,.38)*sin(pi*u)**.55
    return frames


def coil_bowwash():
    # A bow wave parts in two breaths. A brief low throat note passes through
    # the first wash, followed by air bubbling back through the salt water.
    duration = 1.72
    rng = Random(3819)
    frames = []
    low = middle = phase = 0.
    for i in range(round(RATE * duration)):
        t = i / RATE
        noise = rng.uniform(-1., 1.)
        low += .023 * (noise - low)
        middle += .18 * (noise - middle)
        phase += TAU * (105. + 32. * sin(pi * t / duration)) / RATE
        breaker = .84 * exp(-((t - .48) / .26)**2) + .6 * exp(-((t - 1.12) / .29)**2)
        water = .8 * low + .45 * (middle - low) + .12 * (noise - middle)
        throat = .062 * (sin(phase) + .32 * sin(2 * phase)) * exp(-((t - .56) / .31)**2)
        frames.append(swell(t, duration, .055, .18) * (breaker * water + throat))
    return frames


def write(name, frames, peak, echoes):
    mixed = frames + [0.] * (round(max(delay for delay,_ in echoes)*RATE)+1)
    for delay,level in echoes:
        offset=round(RATE*delay)
        for j,amplitude in enumerate(frames):
            mixed[j+offset] += amplitude*level
    scale = 32767*peak / max(abs(x) for x in mixed)
    data=array('h',(round(x*scale) for x in mixed))
    path=runtime_path('lantern-vale')/'assets/db/data2.db'/name
    path.parent.mkdir(parents=True,exist_ok=True)
    with wave.open(str(path),'wb') as out:
        out.setparams((1,2,RATE,0,'NONE','not compressed'))
        out.writeframes(data.tobytes())


if __name__=='__main__':
    write('bird3.wav',woodland_bird(),.65,((.039,.065),(.086,.024)))
    write('cry.wav',dragon(False),.68,((.069,.12),(.127,.055)))
    write('ridge-dragon-exhale.wav',dragon(True),.56,((.041,.07),))
    write('sounding-coil-bowwash.wav',coil_bowwash(),.64,((.048,.075),(.106,.035)))
    write('cloud-whale-song.wav',cloud_whale(),.67,((.117,.16),(.259,.065)))
