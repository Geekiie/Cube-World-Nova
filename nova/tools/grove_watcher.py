"""Carved owl, folding-arch tread and directional leaf sound for the Knotted Grove."""
import math
import random
import struct
import wave

from asset_paths import runtime_path
from grove_models import Cub


def watcher():
    stone = Cub(17, 16, 26)
    for z, x, y, width, depth in [(0, 0, 0, 17, 16), (1, 1, 1, 15, 14), (2, 2, 2, 13, 12)]:
        stone.box(x, y, z, width, depth, 1, (95 + 9*z, 111 + 7*z, 91 + 5*z))
    for x in (4, 10):
        stone.box(x, 9, 3, 3, 4, 2, (156, 146, 112))
        stone.box(x, 12, 3, 1, 2, 1, (185, 168, 119))
    for z in range(5, 22):
        radius = 5.8 if z < 15 else 6.8
        if z < 7:
            radius -= 7 - z
        for x in range(1, 16):
            for y in range(1, 15):
                if ((x-8)/radius)**2 + ((y-7.4)/(radius*.83))**2 > 1:
                    continue
                feather = ((x//3 + y//3 + z//3) % 3)*5
                pale = 13 if y >= 9 and z >= 14 else 0
                stone.box(x, y, z, 1, 1, 1, (139+feather+pale, 144+feather+pale, 120+feather))
    for side in (0, 1):
        for step in range(8):
            x = (2 + step//3) if side == 0 else (12 - step//3)
            stone.box(x, 3 + step//3, 6+step, 3, 7, 1, (111+4*(step%3), 123, 106))
        for tier in range(4):
            x = (2+tier//2) if side == 0 else (11+tier//2)
            stone.box(x, 5, 22+tier, max(1,4-tier), 5-tier, 1, (137, 145, 120))
        eye = 5 if side == 0 else 11
        stone.box(eye-2, 12, 16, 4, 2, 4, (180, 173, 137))
        stone.box(eye-1, 14, 17, 2, 1, 2, (72, 80, 73))
        stone.box(eye, 14, 18, 1, 1, 1, (189, 157, 85))
        stone.box(eye-2, 13, 20, 5, 2, 1, (150, 155, 121))
    stone.box(7, 13, 14, 3, 3, 3, (155, 137, 99))
    stone.box(8, 14, 13, 1, 2, 1, (140, 119, 89))
    stone.box(3, 3, 2, 3, 2, 1, (100, 126, 76))
    return stone


def threshold():
    tread = Cub(15, 9, 3)
    tread.box(1, 1, 0, 13, 7, 2, (102, 112, 100))
    tread.box(2, 0, 0, 10, 1, 1, (94, 104, 93))
    tread.box(3, 2, 2, 9, 4, 1, (131, 137, 114))
    for x in (4, 7, 10):
        tread.box(x, 3, 2, 1, 2, 1, (163, 144, 104))
    return tread


def leaf_sweep(path):
    rate, duration = 24000, 1.8
    rng = random.Random(452)
    motion = [(rng.uniform(.10, 1.38), rng.uniform(.024, .095), rng.uniform(.13, .46)) for _ in range(18)]
    wood = low = high = former = 0.
    pcm = bytearray()
    for i in range(round(rate*duration)):
        t = i/rate
        noise = rng.uniform(-1, 1)
        wood += .016*(noise-wood)
        low += .18*(noise-low)
        high += .62*(noise-high)
        gust = math.sin(math.pi*t/duration)**2
        flicks = sum(level*math.exp(-((t-start)/span)**2) for start, span, level in motion)
        sample = gust*(.77*wood + .20*(low-wood)) + flicks*.61*(high-former)
        former = high
        pcm.extend(struct.pack("<h", round(32767*max(-.86, min(.86, sample)))))
    with wave.open(str(path), "wb") as out:
        out.setparams((1, 2, rate, 0, "NONE", "not compressed"))
        out.writeframes(pcm)


if __name__ == "__main__":
    models = runtime_path("zzz-nova-motion") / "models"
    watcher().save(models, "52-grove-watching-owl", "")
    threshold().save(models, "53-grove-threshold-tread", "")
    leaf_sweep(runtime_path("lantern-vale") / "assets/db/data2.db/knotted-grove-leaf-turn.wav")
