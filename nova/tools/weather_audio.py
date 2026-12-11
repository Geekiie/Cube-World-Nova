"""Render the short rain beds and distant thunder used by the Alpha mixer."""
import argparse
import array
import math
from pathlib import Path
from asset_paths import runtime_path
import random
import wave


RATE = 22050


def rain(roof):
    rng = random.Random(3849 if roof else 7219)
    samples = [0.0] * int(1.97 * RATE)
    previous = 0.0
    for i in range(len(samples)):
        noise = rng.uniform(-1, 1)
        previous += (.09 if roof else .28) * (noise - previous)
        samples[i] = (.16 if roof else .23) * previous
    # Individual drops ring through canvas and wood. A leaf gives a
    # much shorter, less pitched flick and a broader hiss.
    for _ in range(92 if roof else 275):
        start = rng.randrange(len(samples))
        seconds = rng.uniform(.016, .078) if roof else rng.uniform(.009, .037)
        pitch = rng.uniform(230, 980) if roof else rng.uniform(980, 3600)
        strength = rng.uniform(.07, .26) if roof else rng.uniform(.025, .14)
        count = int(seconds * RATE)
        for n in range(min(count, len(samples) - start)):
            t = n / RATE
            env = min(1, n / 7) * math.exp(-6 * n / count)
            tone = math.sin(2 * math.pi * pitch * t)
            tap = .72 * tone + .28 * rng.uniform(-1, 1) if roof else .78 * rng.uniform(-1, 1) + .22 * tone
            samples[start + n] += env * tap * strength
    return samples


def thunder():
    rng = random.Random(21611)
    samples = [0.0] * (RATE * 4)
    slow = air = 0.0
    for i in range(len(samples)):
        time = i / RATE
        noise = rng.uniform(-1, 1)
        slow += .012 * (noise - slow)
        air += .055 * (noise - air)
        body = 0.0
        for onset, weight, length in ((.10, 1, .7), (.49, .86, 1), (1.13, .83, 1.26), (1.78, .47, .96), (2.33, .31, .84)):
            age = time - onset
            if age >= 0:
                body += weight * (1 - math.exp(-20 * age)) * math.exp(-2.9 * age / length)
        samples[i] = body * (2.6 * slow + .32 * air + .045 * math.sin(245 * time + .5 * math.sin(36 * time)))
    return samples


def write(path, samples):
    data = array.array("h")
    for i, value in enumerate(samples):
        envelope = max(0, min(1, i / (RATE * .12), (len(samples) - i - 1) / (RATE * .16)))
        data.append(round(max(-1, min(1, value * envelope)) * 32767))
    with wave.open(str(path), "wb") as stream:
        stream.setparams((1, 2, RATE, 0, "NONE", "not compressed"))
        stream.writeframes(data.tobytes())


if __name__ == "__main__":
    default = runtime_path("lantern-vale") / "assets/db/data2.db"
    parser = argparse.ArgumentParser()
    parser.add_argument("--out", type=Path, default=default)
    destination = parser.parse_args().out
    destination.mkdir(parents=True, exist_ok=True)
    for name, waveform in (("leaves", rain(False)), ("roof", rain(True)), ("thunder", thunder())):
        write(destination / ("weather-" + name + ".wav"), waveform)
