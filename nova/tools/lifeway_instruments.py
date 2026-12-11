"""2.2.39 lifeways: the traveler's lute and hand drum (Lifeways.h), models and voices.

- Traveler's Lute (lifeway::LuteItem): a round-backed lute, pale soundboard with a dark rosette, a
  slim neck and a bent-back pegbox, four light strings. Alpha item style, cropped close.
- Hand Drum (lifeway::DrumItem): a short wooden shell with a red band and cord lacing, a cream skin.
- nova-lute-pluck.wav: one plucked gut string (Karplus-Strong), played at the song's pitches.
- nova-hand-drum.wav: one hand stroke on a goatskin: a dropping low tone and a short slap.

Models go to additions/zz-nova-fieldcraft/models (rows appended to model-slots.tsv by hand), the
voices to additions/zzz-nova-motion/assets/db/data2.db.
"""
import math
import random
import struct
import wave
from array import array
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]
MODELS = ROOT / "additions" / "zz-nova-fieldcraft" / "models"
VOICES = ROOT / "additions" / "zzz-nova-motion" / "assets" / "db" / "data2.db"
PREFIX = "z" * 14 + "-lifeway-"


def write(name, dims, vox):
    w, d, h = dims
    data = bytearray(w * d * h * 3)
    bands = max(1, (h + 1) // 2)
    for (x, y, z), c in vox.items():
        assert 0 <= x < w and 0 <= y < d and 0 <= z < h, (name, x, y, z)
        f = .9 + .14 * (z // 2) / max(1, bands - 1)
        i = 3 * ((z * d + y) * w + x)
        data[i:i + 3] = bytes(max(8, min(255, round(q * f))) for q in c)
    (MODELS / name).write_bytes(struct.pack("<3i", w, d, h) + data)


BACK, RIM, BOARD, HOLE, NECK, PEG, STRING = (170, 104, 50), (128, 74, 34), (226, 186, 116), (58, 34, 20), (118, 70, 34), (86, 50, 26), (242, 238, 222)


def lute():
    v = {}
    # the round back and the soundboard: a pear seen from above, y 0..9
    for y in range(10):
        half = 3.6 * math.sin(math.pi * (y + .5) / 11) ** .7
        for x in range(9):
            dx = abs(x - 4)
            if dx > half:
                continue
            v[x, y, 0] = RIM if dx > half - 1 else BACK
            v[x, y, 1] = BACK if dx > half - 1 else BOARD
            if dx <= half - 1.6:
                v[x, y, 2] = BOARD
    for x, y in ((4, 5), (3, 5), (5, 5), (4, 6), (4, 4)):
        v[x, y, 2] = HOLE
    v[4, 1, 2] = RIM  # the bridge
    v[3, 1, 2] = RIM
    v[5, 1, 2] = RIM
    # the neck and the bent-back pegbox
    for y in range(10, 17):
        v[4, y, 1] = NECK
        v[3, y, 1] = NECK
        v[5, y, 1] = NECK
    for y in range(17, 20):
        v[4, y, 2 + (y - 17) // 2] = PEG
        v[3, y, 2 + (y - 17) // 2] = NECK
        v[5, y, 2 + (y - 17) // 2] = NECK
    for y in (17, 19):
        v[2, y, 2 + (y - 17) // 2] = PEG
        v[6, y, 2 + (y - 17) // 2] = PEG
    # strings from the bridge over the board and up the neck
    for y in range(2, 17):
        z = 3 if y < 10 else 2
        for x in (3, 5):
            if (x, y, z - 1) in v or z == 2:
                v[x, y, z] = STRING
    return (9, 20, 5), v


SHELL, SHELL_D, BAND, SKIN, SKIN_D, CORD = (152, 94, 48), (116, 70, 34), (184, 44, 40), (238, 224, 190), (210, 192, 150), (104, 66, 36)


def drum():
    v = {}
    r = 4.6
    for z in range(7):
        for y in range(10):
            for x in range(10):
                d = math.hypot(x - 4.5, y - 4.5)
                if d > r:
                    continue
                if z == 6:
                    v[x, y, z] = SKIN_D if d > r - 1 else SKIN
                elif d > r - 1.2:
                    if z in (1, 2):
                        v[x, y, z] = BAND
                    elif (round(math.degrees(math.atan2(y - 4.5, x - 4.5))) // 30 + z) % 3 == 0:
                        v[x, y, z] = CORD
                    else:
                        v[x, y, z] = SHELL if z > 2 else SHELL_D
    return (10, 10, 7), v


def save(path, samples, rate):
    with wave.open(str(path), "wb") as out:
        out.setparams((1, 2, rate, 0, "NONE", "not compressed"))
        out.writeframes(samples.tobytes())


def pluck(rate=32000):
    rnd = random.Random(2239)
    period = round(rate / 330.)
    ring = [rnd.uniform(-1, 1) for _ in range(period)]
    # a softer pick: smooth the burst once
    ring = [(ring[i] + ring[i - 1]) * .5 for i in range(period)]
    samples = array("h")
    total = round(.95 * rate)
    i = 0
    for n in range(total):
        a = ring[i]
        b = ring[(i + 1) % period]
        ring[i] = .4985 * (a + b)
        i = (i + 1) % period
        fade = min(1., (total - n) / (.08 * rate))
        attack = min(1., n / (.002 * rate))
        samples.append(round(32767 * .55 * a * fade * attack))
    save(VOICES / "nova-lute-pluck.wav", samples, rate)


def hand_drum(rate=32000):
    rnd = random.Random(39)
    samples = array("h")
    total = round(.46 * rate)
    phase = 0.
    noise = 0.
    for n in range(total):
        t = n / rate
        pitch = 118. * (1 + .55 * math.exp(-t * 38))
        phase += 2 * math.pi * pitch / rate
        body = math.sin(phase) + .25 * math.sin(2.02 * phase) * math.exp(-t * 20)
        noise = .55 * noise + .45 * rnd.uniform(-1, 1)
        slap = noise * math.exp(-t * 95)
        env = math.exp(-t * 9.5) * min(1., n / (.0015 * rate))
        fade = min(1., (total - n) / (.04 * rate))
        samples.append(round(32767 * .6 * (body * env + .45 * slap) * fade / 1.3))
    save(VOICES / "nova-hand-drum.wav", samples, rate)


if __name__ == "__main__":
    MODELS.mkdir(parents=True, exist_ok=True)
    VOICES.mkdir(parents=True, exist_ok=True)
    write(PREFIX + "lute.cub", *lute())
    write(PREFIX + "drum.cub", *drum())
    pluck()
    hand_drum()
