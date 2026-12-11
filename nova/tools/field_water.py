"""The running-water beds (field-trickle, field-stream, field-brook, field-rapids, field-falls): seamless 16 s loops, 24 kHz mono.

Running water is heard as bubbles: each one a short rising tone that dies away in a few hundredths of
a second, hundreds a second, over the soft hiss of the moving surface. A brook is mostly the bubbles
(a babble); a fall is mostly the hiss with the bubbles buried in it and very little rumble.

    python -B field_water.py <output folder>
"""
import sys, wave
import numpy as np

SR, SECONDS = 24000, 16
N = SR * SECONDS


def periodic_noise(rng, shape):
    """Noise whose spectrum follows shape(f); periodic over the loop, so it has no seam."""
    f = np.fft.rfftfreq(N, 1 / SR)
    mag = shape(f)
    spec = mag * np.exp(2j * np.pi * rng.random(len(f)))
    spec[0] = 0
    x = np.fft.irfft(spec, N)
    return x / np.sqrt((x ** 2).mean())


def slow(rng, rate, depth):
    """A slow periodic swell around 1 (rate: about how many swells a second)."""
    x = periodic_noise(rng, lambda f: (f < rate) * 1.0)
    return 1 + depth * np.clip(x / 2.5, -1, 1)


def bubbles(rng, per_second, f_lo, f_hi, swell):
    out = np.zeros(N)
    count = int(per_second * SECONDS)
    starts = rng.integers(0, N, count)
    for s in starts:
        f0 = f_lo * (f_hi / f_lo) ** rng.random()
        tau = (.012 + .03 * rng.random()) * (900 / f0) ** .5      # low bubbles ring longer
        n = int(min(SR * tau * 6, SR * .25))
        t = np.arange(n) / SR
        rise = 1 + (.25 + .6 * rng.random()) * t / (tau * 4)        # the pitch climbs as it dies
        tone = np.sin(2 * np.pi * f0 * np.cumsum(rise) / SR)
        env = np.exp(-t / tau) * np.minimum(1, t / .0015)
        amp = rng.random() ** 2.2 * swell[s]
        idx = (s + np.arange(n)) % N
        out[idx] += amp * env * tone
    return out / np.sqrt((out ** 2).mean())


def band(lo, hi, tilt=0.0):
    def shape(f):
        g = 1 / (1 + (lo / np.maximum(f, 1)) ** 4) / (1 + (f / hi) ** 4)
        return g * np.maximum(f, 1) ** tilt
    return shape


def save(path, x, rms):
    x = x / np.sqrt((x ** 2).mean()) * rms
    x = np.tanh(x * 1.4) / 1.4                                      # no hard clips on a loud bubble
    w = wave.open(path, "wb")
    w.setnchannels(1); w.setsampwidth(2); w.setframerate(SR)
    w.writeframes((np.clip(x, -1, 1) * 32767).astype("<i2").tobytes())
    w.close()


def main(out):
    rng = np.random.default_rng(700)
    # Brook: a babble of small bright bubbles and a few rounder ones, a thin hiss under them.
    swell = slow(rng, .7, .55)
    brook = (1.0 * bubbles(rng, 150, 900, 5200, swell) + .55 * bubbles(rng, 30, 380, 1100, swell)
             + .30 * periodic_noise(rng, band(1500, 7000, -.2)) * slow(rng, 1.5, .35))
    save(out + "/field-brook.wav", brook, .075)
    # Falls: the hiss of falling water, bright, with a body round 400 to 2000 Hz and a little weight below.
    swell = slow(rng, .5, .25)
    falls = (1.0 * periodic_noise(rng, band(350, 6500, -.45)) * slow(rng, 2.5, .18)
             + .35 * periodic_noise(rng, band(110, 420, 0)) * slow(rng, .8, .3)
             + .45 * bubbles(rng, 420, 500, 4200, swell) + .25 * bubbles(rng, 60, 220, 700, swell))
    save(out + "/field-falls.wav", falls, .16)
    # Trickle: a thread of water. Few, small, bright bubbles and drips; almost no hiss.
    swell = slow(rng, 1.2, .7)
    trickle = (1.0 * bubbles(rng, 26, 1400, 6500, swell) + .5 * bubbles(rng, 7, 600, 1500, swell)
               + .06 * periodic_noise(rng, band(2500, 8000, -.2)))
    save(out + "/field-trickle.wav", trickle, .05)
    # Stream: level water moving lightly. A soft even wash with a few quiet lapping bubbles.
    swell = slow(rng, .4, .35)
    stream = (1.0 * periodic_noise(rng, band(700, 4200, -.6)) * slow(rng, .6, .3)
              + .45 * bubbles(rng, 45, 500, 2600, swell))
    save(out + "/field-stream.wav", stream, .06)
    # Rapids: rough water over rock. Heavier and busier than the brook, churning, with low gurgles.
    swell = slow(rng, 1.8, .45)
    rapids = (1.0 * periodic_noise(rng, band(260, 5200, -.4)) * slow(rng, 4.0, .35)
              + .8 * bubbles(rng, 320, 420, 3600, swell) + .5 * bubbles(rng, 90, 180, 600, swell))
    save(out + "/field-rapids.wav", rapids, .13)


if __name__ == "__main__":
    main(sys.argv[1])
