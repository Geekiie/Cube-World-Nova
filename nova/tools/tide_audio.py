"""Build the mono PCM shore, submerged and reef cues for the native ambience mixer."""
from pathlib import Path
import wave

import numpy as np

RATE = 24000
OUT = Path(__file__).resolve().parents[1]/"overrides/lantern-vale/assets/db/data2.db"


def band(rng, count, lo, hi):
    # A periodic, band-limited pressure signal. There is no cut through a
    # nonperiodic noise buffer at the point where the game loops the sound.
    f = np.fft.rfftfreq(count, 1/RATE)
    edge = np.maximum(0, np.minimum((f-lo)/(hi-lo), (hi-f)/(hi-lo)))
    spectrum = edge**1.4 * np.exp(2j*np.pi*rng.random(len(f)))
    result = np.fft.irfft(spectrum, n=count)
    return result / np.sqrt(np.mean(result*result))


def bed(name, seconds):
    n = RATE*seconds
    phase = np.arange(n)*2*np.pi/n
    rng = np.random.default_rng(3428 if name=="shore-wash" else 5621)
    if name=="shore-wash":
        # Different fronts arrive across the same beach. The quieter backwash
        # lives in a narrower band below the forward curl.
        crest = (.5+.5*np.cos(3*phase+.86*np.sin(phase)+.30*np.sin(5*phase)))**2.4
        return ((.10+.48*crest)*band(rng,n,95,680) +
                (.07+.13*(1-crest))*band(rng,n,52,230) +
                .055*crest*band(rng,n,560,1260))
    pressure = .70+.16*np.cos(2*phase)+.10*np.sin(5*phase+.2)
    return pressure*band(rng,n,48,145) + (.12+.06*np.cos(3*phase))*band(rng,n,135,315)


def taps(length, events):
    t = np.arange(round(length*RATE))/RATE
    out = np.zeros_like(t)
    for start, freq, decay, pitch_drop, weight in events:
        span = np.maximum(0,t-start)
        env = (1-np.exp(-span/.004))*np.exp(-span/decay)
        phase = 2*np.pi*freq*(span+pitch_drop*.036*(1-np.exp(-span/.036)))
        out += weight*env*(np.sin(phase)+.24*np.sin(2.17*phase)+.10*np.sin(3.09*phase))
    return out*np.minimum(1,(length-t)/.025)


def write(name, samples, peak):
    samples = samples - np.mean(samples)
    pcm = np.rint(samples*peak*32767/np.max(np.abs(samples))).astype("<i2")
    with wave.open(str(OUT/(name+".wav")),"wb") as stream:
        stream.setparams((1,2,RATE,len(pcm),"NONE","not compressed"))
        stream.writeframes(pcm.tobytes())


def main():
    write("shore-wash", bed("shore-wash",17), .65)
    write("water-below", bed("water-below",13), .59)
    write("reef-shell",taps(.75,[(0,634,.052,.14,1),(.084,410,.040,.1,.58),(.27,518,.029,.08,.27)]),.61)
    write("reef-low",taps(1.22,[(0,95,.19,.46,1),(.09,125,.11,.31,.38),(.43,86,.15,.23,.52)]),.59)
    write("reef-tick",taps(.55,[(0,1180,.019,.19,.9),(.041,879,.022,.2,.58),(.18,732,.015,.12,.36)]),.56)
    write("bell-hull",taps(1.72,[(0,184,.33,.03,1),(.11,306,.19,.015,.36),(.42,131,.23,.06,.31)]),.61)


if __name__=="__main__":
    main()
