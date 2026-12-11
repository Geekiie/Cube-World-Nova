"""Carve Una's road kitchen, striped canvas roof, shutter rail, galley and shafts."""

import math
import random
import struct
import wave

from asset_paths import runtime_path
from grove_models import Cub


def carriage():
    m = Cub(30, 46, 36)
    wood, dark, light = (146, 99, 56), (88, 61, 44), (177, 131, 81)
    iron, brass = (79, 82, 78), (169, 140, 77)
    canvas, crease = (212, 193, 154), (174, 154, 125)
    rust, stripe = (150, 83, 53), (172, 103, 67)
    # Raised floor, iron axles, crossed wheel hangers and the forward shaft.
    for x in (9, 22):
        m.box(x, 3, 7, 3, 36, 3, dark)
    for y in (10, 31):
        m.box(3, y, 6, 25, 2, 2, iron)
    for y in range(3, 39):
        m.box(5, y, 10, 21, 1, 2, dark if y%5==0 else wood)
    for i in range(16):
        m.box(5-i//5, 30+i, 9+i//7, 2, 1, 2, light)
    # The left side has a half-counter and a separate rear bunk. The space
    # toward the shafts stays open so Una can greet a traveler from the lane.
    m.box(5, 4, 12, 19, 2, 8, wood)
    m.box(22, 4, 12, 3, 33, 6, wood)
    for y in (5, 36):
        for x in (6, 23):
            m.box(x, y, 12, 2, 2, 18, dark)
    for y in (19, 29):
        m.box(5, y, 11, 3, 2, 5, dark)
    m.box(3, 18, 16, 9, 15, 2, light)
    m.box(5, 19, 13, 2, 12, 3, wood)
    # A rolled quilt and stitched bolster sit across the far end of the bunk.
    m.box(10, 7, 12, 12, 9, 3, (104, 118, 111))
    m.box(11, 8, 15, 10, 2, 2, canvas)
    for y in (11, 14):
        m.box(10, y, 15, 12, 1, 1, (142, 168, 150))
    m.box(19, 19, 15, 5, 9, 2, dark)
    for y in (20, 24):
        m.box(20, y, 17, 3, 2, 2, (160, 114, 68))
        m.box(20, y, 19, 3, 2, 1, brass)
    # Two iron corner posts hold a visible work lamp above the counter.
    m.box(5, 30, 24, 1, 3, 3, iron)
    m.box(4, 29, 20, 3, 3, 4, brass)
    m.box(4, 29, 21, 3, 3, 2, (233, 175, 78))
    m.box(4, 29, 24, 3, 3, 1, iron)
    # The fixed roof has a barrel section, sewn seams and a short back flap
    # only. Neither a tent wall nor an upright closes the entire serving side.
    for x in range(2, 28):
        z = 30+(12-abs(x-14))//3
        for y in range(1, 42):
            band = y in (5, 6, 16, 17, 28, 29, 38)
            fabric = stripe if band else (crease if y%11==0 else canvas)
            m.box(x, y, z, 1, 1, 2, fabric)
        m.box(x, 1, z-2, 1, 1, 2, crease)
    for y in (6, 19, 35):
        m.box(25, y, 18, 1, 1, 10, rust)
    m.box(2, 3, 28, 2, 37, 2, light)
    return m


def canvas_sound(path):
    # A heavy cloth roll brushes the timber, followed by a single cleat knock.
    # One mechanical action triggers this sample at the awning in world space.
    rate = 22050
    rng = random.Random(892)
    air = grain = 0.
    data = bytearray()
    for i in range(int(.77*rate)):
        t = i/rate
        raw = rng.uniform(-1, 1)
        air += .10*(raw-air)
        grain += .025*(air-grain)
        envelope = math.sin(math.pi*min(t/.53, 1))**1.6
        weave = (.43+.09*math.sin(47*t))*(air-grain)*envelope
        knock = 0
        for start, amplitude in ((.47, .28), (.54, .115)):
            d = t-start
            if d>=0:
                knock += amplitude*math.exp(-d*37)*(math.sin(2*math.pi*198*d)+.34*math.sin(2*math.pi*387*d))
        data.extend(struct.pack("<h", int(26000*math.tanh(weave+knock))))
    with wave.open(str(path),"wb") as f:
        f.setparams((1,2,rate,0,"NONE","not compressed"))
        f.writeframes(data)


if __name__ == "__main__":
    carriage().save(runtime_path("zzz-nova-motion")/"models", "56-unas-canvas-carriage", prefix="")
    canvas_sound(runtime_path("lantern-vale")/"assets/db/data2.db/una-canvas-cleat.wav")
