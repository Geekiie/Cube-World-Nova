"""Build Cindertrail's animated CUB parts and the two woodland contact calls."""
from array import array
import math
import random
import wave

from asset_paths import runtime_path
from grove_models import Cub


RUSSET = (172, 87, 49)
AMBER = (198, 110, 60)
RUST = (138, 70, 47)
SHADE = (99, 58, 48)
SOOT = (59, 51, 50)
CREAM = (219, 204, 169)
PALE = (194, 178, 146)
EYE = (146, 207, 182)


def mask():
    part = Cub(13, 15, 14)
    part.cross_section(1, 1, 3, 11, 8, 6, RUSSET)
    part.cross_section(2, 3, 8, 9, 6, 2, AMBER)
    for x in (1, 8):
        part.box(x, 1, 8, 4, 3, 3, SOOT)
        part.box(x + 1, 1, 11, 2, 2, 2, SOOT)
        part.box(x + 1, 3, 9, 2, 1, 2, PALE)
    for x in (0, 9):
        part.box(x, 5, 3, 4, 5, 3, CREAM)
        part.box(x+1, 8, 6, 3, 2, 2, SOOT)
        part.box(x+2, 9, 7, 1, 1, 1, EYE)
    part.cross_section(3, 6, 3, 7, 6, 4, AMBER)
    part.box(4, 9, 3, 5, 4, 2, CREAM)
    part.box(5, 12, 4, 3, 2, 2, SOOT)
    return part


def coat():
    part = Cub(10, 18, 9)
    part.cross_section(1, 1, 2, 8, 16, 5, RUSSET)
    part.cross_section(2, 3, 6, 6, 12, 2, AMBER)
    part.cross_section(1, 10, 1, 8, 7, 3, PALE)
    part.box(2, 15, 2, 6, 3, 5, CREAM)
    for x in (1, 8):
        part.box(x, 4, 2, 1, 5, 2, RUST)
    return part


def stocking():
    part = Cub(5, 6, 10)
    part.cross_section(0, 1, 5, 5, 4, 5, RUSSET)
    part.box(1, 2, 2, 3, 3, 4, SHADE)
    part.cross_section(0, 1, 0, 5, 5, 3, SOOT)
    return part


def brush():
    # The animated tail attaches at the final row, with the white tip aft.
    part = Cub(9, 17, 11)
    for y in range(17):
        width = min(4, 1+y//2, 1+(16-y)//2)
        middle = 6-min(y//6,2)
        tint = CREAM if y <= 3 else PALE if y==4 else RUSSET
        for dz in range(-width,width+1):
            half = max(0,width-max(0,abs(dz)-1))
            color = AMBER if y>4 and dz>=width-1 else RUST if y>4 and dz<-1 else tint
            part.box(4-half, y, middle+dz, 2*half+1, 1, 1, color)
    return part


def call():
    rate = 22050
    rng = random.Random(32582)
    samples = [0.] * int(1.12*rate)
    for start, duration, base, gain in ((.08,.20,1140,.46),(.54,.27,982,.35)):
        phase = breath = 0.
        for i in range(round(duration*rate)):
            t = i/rate
            shape = t/duration
            pitch = base*(.79+.43*math.sin(math.pi*shape)-.28*shape)
            phase += 2*math.pi*pitch/rate
            breath = .53*breath+.47*rng.uniform(-1,1)
            voice = .60*math.sin(phase)+.25*math.sin(2*phase+.23)+.075*math.sin(4*phase)
            envelope = (1-math.exp(-t*105))*math.exp(-2.7*shape)*math.sin(math.pi*shape)**.5
            samples[round(start*rate)+i] += gain*envelope*(voice+.19*breath)
    path=runtime_path("lantern-vale")/"assets/db/data2.db/cindertrail-call.wav"
    path.parent.mkdir(parents=True,exist_ok=True)
    with wave.open(str(path),"wb") as output:
        output.setparams((1,2,rate,0,"NONE","not compressed"))
        output.writeframes(array("h",(round(v*32767) for v in samples)).tobytes())


if __name__=="__main__":
    dest=runtime_path("zz-nova-fieldcraft")/"models"
    dest.mkdir(parents=True,exist_ok=True)
    for name, maker in (("mask",mask),("coat",coat),("stocking",stocking),("brush",brush)):
        maker().save(dest,"cindertrail-"+name,"z"*40+"-")
    call()
