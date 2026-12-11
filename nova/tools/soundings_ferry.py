"""Build the Narmor ferry hull and the two strikes of its harbor bell."""
from array import array
from math import exp, pi, sin
import struct
import wave

from asset_paths import runtime_path
from grove_models import Cub


def build_hull():
    hull = Cub(11, 21, 16)
    keel, strake, tar = (57, 67, 79), (86, 114, 121), (46, 57, 68)
    rail, rope, brass = (131, 157, 150), (161, 151, 116), (173, 151, 92)
    planks = [(119, 127, 119), (132, 139, 126), (109, 122, 119)]
    width = [1, 2, 3, 3, 4, 4, 4, 4, 4, 4, 4, 4, 4, 4, 4, 4, 3, 3, 2, 1, 0]
    for y, half in enumerate(width):
        for z in range(4):
            spread = max(0, half - max(0, 2-z))
            for x in range(5-spread, 6+spread):
                color = keel if z == 0 else strake if z == 1 else tar if z == 2 else planks[(x+y//4)%3]
                hull.box(x, y, z, 1, 1, 1, color)
        if y > 2:
            for x in {5-half, 5+half}:
                hull.box(x, y, 4, 1, 1, 1, rail)
                if y in (4, 8, 12, 16):
                    hull.box(x, y, 5, 1, 1, 1, rope)
    # The stern opens onto the jetty. Old thwarts and a tiny compass sit out of the passage.
    hull.box(3, 5, 4, 1, 3, 1, strake)
    hull.box(7, 5, 4, 1, 3, 1, strake)
    hull.box(7, 13, 4, 1, 2, 2, brass)
    hull.box(7, 14, 6, 1, 1, 1, (129, 230, 203))
    hull.box(5, 11, 4, 1, 1, 11, tar)
    hull.box(0, 11, 12, 11, 1, 1, rail)
    # A bowed, worn square sail has loose lower panels and a three-star stitched constellation.
    for x in range(1, 10):
        billow = 1 if 2 <= x <= 8 else 0
        hem = (8,8,7,7,7,8,9,8,8)[x-1]
        for z in range(hem, 12):
            face = 11 + (billow if z < 11 else 0)
            color = (143, 179, 180) if x in (1,4,7,9) else (174, 200, 194)
            if (x,z) in ((3,10),(4,9),(5,9),(6,10),(7,11)):
                color = (109, 148, 167) if x in (4,6) else (214, 224, 199)
            hull.box(x, face, z, 1, 1, 1, color)
    hull.box(5, 11, 14, 1, 1, 2, brass)
    hull.box(5, 12, 15, 1, 3, 1, (101, 157, 153))
    hull.box(5, 15, 14, 1, 2, 1, (117, 178, 169))
    for side in (1,9):
        for z in range(5,12):
            x = side + ((5-side)*(z-5))//8
            hull.box(x, 10-(11-z)//2, z, 1, 1, 1, rope)
    # A pair of caged signal lamps marks the open stern at night.
    for x in (3,7):
        hull.box(x, 3, 4, 1, 1, 2, tar)
        hull.box(x, 3, 6, 1, 1, 1, (180, 245, 211))
        hull.box(x, 3, 7, 1, 1, 1, brass)
    directory = runtime_path("zz-nova-fieldcraft")/"models"
    hull.save(directory, "soundings-ferry", prefix="zzzzzzzzzzzzzzz-")


def build_bell():
    rate = 22050
    signal = array("h")
    for frame in range(int(3.1*rate)):
        t = frame/rate
        value = 0
        for start, gain in ((0, 1), (.53, .49)):
            u = t-start
            if u < 0:
                continue
            for hz, energy, decay in ((294,.4,1.9),(706,.22,2.8),(881,.17,3.4),(1264,.11,5.7),(1730,.04,8.1)):
                value += gain*energy*(1-exp(-120*u))*exp(-decay*u)*sin(2*pi*hz*u)
        signal.append(round(value*17000*min(1,(3.1-t)/.12)))
    path = runtime_path("lantern-vale")/"assets/db/data2.db/soundings-bell.wav"
    with wave.open(str(path),"wb") as out:
        out.setparams((1,2,rate,0,"NONE","not compressed"))
        out.writeframes(signal.tobytes())


if __name__ == "__main__":
    build_hull()
    build_bell()
