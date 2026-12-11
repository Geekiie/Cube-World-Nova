"""The guild's reading table, scaled to its original pair of benches."""
import math
import random
import struct
import wave
from asset_paths import runtime_path
from grove_models import Cub


def carve(folder):
    desk = Cub(24, 14, 12)
    oak, grain, edge = (112, 81, 57), (143, 104, 70), (92, 66, 52)
    for x in (1, 20):
        for y in (1, 10):
            desk.box(x, y, 0, 3, 3, 7, oak)
            desk.box(x, y, 0, 3, 3, 1, edge)
    for y in (2, 11):
        desk.box(3, y, 3, 18, 1, 1, edge)
    for y in (0, 4, 8, 12):
        desk.box(0, y, 7, 24, min(4, 14-y), 1, grain)
        desk.box(0, y, 7, 24, 1, 1, oak)
    desk.box(0, 0, 6, 24, 1, 1, edge)
    desk.box(0, 13, 6, 24, 1, 1, edge)
    # Worn oxblood binding, stepped fore edges and gathering down the spine.
    leather, brass = (115, 61, 51), (185, 149, 86)
    pages, margin, ink = (222, 200, 151), (191, 164, 123), (80, 79, 70)
    desk.box(3, 2, 8, 15, 10, 1, leather)
    for x in (3, 16):
        for y in (2, 10):
            desk.box(x, y, 8, 2, 2, 1, brass)
    for x in (4, 11):
        desk.box(x, 3, 9, 6, 8, 1, margin)
        desk.box(x, 3, 10, 6, 8, 1, pages)
    desk.box(10, 3, 9, 1, 8, 1, (157, 124, 92))
    desk.box(10, 1, 8, 1, 3, 1, (71, 107, 112))
    for x, y, length in ((5,5,3),(5,7,4),(5,9,2),(12,5,4),(12,8,2)):
        desk.box(x, y, 10, length, 1, 1, ink)
    desk.box(14, 9, 10, 2, 2, 1, (143, 65, 53))
    # Quill cut on a bias, sitting in a small squared ink pot.
    desk.box(19, 7, 8, 3, 3, 2, (56, 67, 70))
    desk.box(20, 8, 10, 1, 1, 1, brass)
    desk.box(21, 8, 11, 2, 1, 1, (202, 191, 157))
    desk.save(folder, "-expedition-register", prefix="z"*96)


def paper_sound(folder):
    # The page flexes, brushes a thumb, then settles against the wooden board.
    folder.mkdir(parents=True, exist_ok=True)
    rate = 22050
    noise = random.Random(342)
    low = slower = 0.
    samples = bytearray()
    for frame in range(int(.42*rate)):
        t = frame/rate
        low += .30*(noise.uniform(-1, 1)-low)
        slower += .055*(low-slower)
        lift = math.exp(-((t-.08)/.045)**2)
        brush = math.exp(-((t-.20)/.073)**2)
        grain = .72+.28*math.cos(2*math.pi*(64*t+40*t*t))
        knock = max(0., t-.295)
        settled = math.sin(2*math.pi*175*knock)*math.exp(-knock*80) if t>.295 else 0.
        pressure = (.31*lift+.54*brush)*grain*(low-slower)+.08*settled
        fade = min(1.,t/.013,(.42-t)/.028)
        samples.extend(struct.pack("<h", round(32760*pressure*fade)))
    with wave.open(str(folder/"guild-folio.wav"),"wb") as audio:
        audio.setparams((1,2,rate,0,"NONE","not compressed"))
        audio.writeframes(samples)


if __name__ == "__main__":
    carve(runtime_path("zz-nova-fieldcraft")/"models")
    paper_sound(runtime_path("wollay-quests")/"assets/db/data2.db")
