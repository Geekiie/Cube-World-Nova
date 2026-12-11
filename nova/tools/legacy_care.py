"""Build the retired innkeeper's hazel ladle and the cloth sound of a two-person lift."""
import math
import random
import struct
import wave

from asset_paths import runtime_path
from grove_models import Cub


def serving_spoon():
    spoon = Cub(7, 17, 6)
    for y in range(11):
        height = 2 if y >= 7 else 3
        spoon.box(3, y, height, 2, 1, 2, (133 + y % 3 * 7, 90 + y % 2 * 6, 49))
        if 1 <= y <= 3:
            spoon.box(3, y, height + 1, 2, 1, 1, (92, 61 + y * 2, 42))
    for x in range(7):
        for y in range(9, 17):
            radius = ((x - 3.2) / 3.4) ** 2 + ((y - 12.5) / 4.0) ** 2
            if radius > 1:
                continue
            top = 1 if radius < .42 else 2 if radius < .72 else 3
            spoon.box(x, y, top - 1, 1, 1, 2, (146 + top * 9, 94 + top * 8, 52 + top * 5))
    return spoon


def cloak_sound(path):
    rate = 24000
    rng = random.Random(458)
    bass = cloth = last = 0.
    pcm = bytearray()
    bursts = ((.12, .078, .75), (.248, .045, .40), (.37, .095, .53))
    for frame in range(int(.74 * rate)):
        t = frame / rate
        noise = rng.uniform(-1, 1)
        bass += .031 * (noise - bass)
        cloth += .38 * (noise - cloth)
        friction = sum(amp * math.exp(-((t - start) / width) ** 2) for start, width, amp in bursts)
        fiber = .08 * math.sin(2 * math.pi * (470 * t + 65 * t*t)) * math.exp(-((t-.21)/.044)**2)
        sample = friction * (.72 * bass + .37 * (cloth - bass) + .10 * (cloth - last)) + fiber
        last = cloth
        pcm.extend(struct.pack("<h", round(32000 * sample)))
    with wave.open(str(path), "wb") as audio:
        audio.setparams((1, 2, rate, 0, "NONE", "not compressed"))
        audio.writeframes(pcm)


if __name__ == "__main__":
    serving_spoon().save(runtime_path("zzz-nova-motion") / "models", "57-hazel-serving-spoon", "")
    cloak_sound(runtime_path("lantern-vale") / "assets/db/data2.db/lifting-the-travel-cloak.wav")
