"""Render the three offset takes of rain on leaves and on timber eaves."""
import wave

import numpy as np
from scipy.signal import butter, sosfilt
from asset_paths import runtime_path


DEST = runtime_path("lantern-vale") / "assets/db/data2.db"
RATE = 24000
SECONDS = 3.85


def band(samples, low, high):
    return sosfilt(butter(2, [low, high], btype="bandpass", fs=RATE, output="sos"), samples)


def render(roof, take):
    rng = np.random.default_rng(72441 + 8191 * take + 37 * roof)
    count = round(RATE * SECONDS)
    air = band(rng.standard_normal(count), 170 if roof else 390, 1800 if roof else 7100)
    slow = np.interp(np.arange(count), np.linspace(0, count - 1, 11), rng.uniform(.7, 1.1, 11))
    samples = air * slow * (.055 if roof else .105)
    # Tiny individual contacts come forward and recede against diffuse rain.
    for _ in range(120 if roof else 355):
        start = rng.integers(0, count)
        decay = rng.uniform(.010, .042) if roof else rng.uniform(.003, .020)
        n = min(count - start, round(RATE * decay * 5))
        t = np.arange(n) / RATE
        tap = band(rng.standard_normal(n), 320 if roof else 1450, 2800 if roof else 9700)
        if roof:
            fundamental = rng.uniform(190, 390)
            tap += .30 * np.sin(2*np.pi*fundamental*t) * np.exp(-t/.013)
        envelope = (1-np.exp(-t/.0008)) * np.exp(-t/decay)
        samples[start:start+n] += tap * envelope * rng.uniform(.05,.28)
    t = np.arange(count) / RATE
    fade = np.sqrt(np.clip(t/.65, 0, 1) * np.clip((SECONDS-t)/.65, 0, 1))
    samples *= fade
    samples *= (.105 if roof else .13) / np.sqrt(np.mean(samples**2))
    samples = np.tanh(samples)
    suffix = ("", "-second", "-third")[take]
    name = "weather-" + ("roof" if roof else "leaves") + suffix + ".wav"
    with wave.open(str(DEST / name), "wb") as stream:
        stream.setparams((1,2,RATE,0,"NONE","not compressed"))
        stream.writeframes(np.rint(samples * 32767).astype("<i2").tobytes())
    print(name, round(float(np.sqrt(np.mean(samples**2))), 4), round(float(max(abs(samples))), 4))


if __name__ == "__main__":
    for surface in (False, True):
        for variation in range(3):
            render(surface, variation)
