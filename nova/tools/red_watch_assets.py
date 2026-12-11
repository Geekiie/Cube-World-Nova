"""Forge the three Red Watch shoulder pieces and record the gate horn."""
import math
from pathlib import Path
import struct
import wave

from asset_paths import runtime_path
from grove_models import Cub


STEEL = (68, 73, 86)
EDGE = (133, 140, 149)
WOOL = (111, 48, 51)
OLD_GOLD = (178, 133, 76)
BONE = (191, 181, 148)
COAL = (64, 49, 57)


def shoulders(folder):
    for member in ("pike", "fletch", "knell"):
        cub = Cub(9, 8, 11)
        cub.cross_section(1, 1, 1, 7, 6, 3, WOOL)
        if member == "pike":
            for layer, (width, depth) in enumerate(((7, 6), (7, 6), (5, 4))):
                cub.cross_section((9-width)//2, (8-depth)//2, 3+layer, width, depth, 1, EDGE if layer == 1 else STEEL)
            for x in (2, 6):
                cub.box(x, 1, 4, 1, 1, 1, OLD_GOLD)
            cub.box(4, 2, 6, 1, 4, 2, EDGE)
        elif member == "fletch":
            cub.box(2, 2, 4, 5, 4, 1, COAL)
            for x, y, height in ((2, 1, 4), (4, 2, 5), (6, 3, 3)):
                cub.box(x, y, 4, 1, 1, height, OLD_GOLD)
                cub.box(x, y, 3+height, 2, 1, 2, BONE)
            cub.box(2, 1, 3, 5, 1, 1, STEEL)
        else:
            cub.cross_section(1, 1, 4, 7, 6, 1, OLD_GOLD)
            cub.box(2, 3, 5, 1, 2, 3, BONE)
            cub.box(6, 3, 5, 1, 2, 3, BONE)
            cub.box(2, 3, 8, 5, 2, 1, OLD_GOLD)
            cub.box(4, 3, 6, 1, 2, 2, STEEL)
            cub.box(3, 2, 5, 3, 4, 1, OLD_GOLD)
        cub.save(folder, "-watch-"+member, prefix="z"*46)


def horn(path):
    rate = 22050
    grains = bytearray()
    for i in range(int(rate*1.83)):
        time = i/rate
        sample = 0.
        for onset, length, frequency, strength in ((0.04, .57, 174.61, .84), (.72, .89, 130.81, .96)):
            t = time-onset
            if 0 < t < length:
                env = min(1., t/.085, (length-t)/.19)
                phase = 2*math.pi*(frequency*t+0.26*(1-math.exp(-15*t))+.038*math.sin(2*math.pi*4.8*t))
                breath = .03*math.sin(phase*7.03+1.3*math.sin(73*t))
                sample += strength*env*(.54*math.sin(phase)+.25*math.sin(2*phase+.3)+.13*math.sin(3*phase)+breath)
        grains.extend(struct.pack("<h", round(20700*sample)))
    with wave.open(str(path), "wb") as wav:
        wav.setparams((1, 2, rate, 0, "NONE", "not compressed"))
        wav.writeframes(grains)


if __name__ == "__main__":
    shoulders(runtime_path("zz-nova-fieldcraft")/"models")
    horn(runtime_path("lantern-vale")/"assets/db/data2.db/red-watch-horn.wav")
