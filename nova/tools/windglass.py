"""Build the Windglass rift, its star crane, and its field recording."""
from array import array
import math
import random
import wave

from asset_paths import runtime_path
from grove_models import Cub


def sky_glass():
    # The seam grows around this lightning-shaped fault. Its two bevels
    # share the central model's bounds so their roots stay joined in motion.
    core, west, east = (Cub(46, 9, 45) for _ in range(3))
    nodes = [(6, 0), (12, 9), (11, 16), (24, 24), (23, 30), (39, 44)]
    rng = random.Random(3319)
    for (ax, az), (bx, bz) in zip(nodes, nodes[1:]):
        for z in range(az, bz+1):
            mid = round(ax+(bx-ax)*(z-az)/(bz-az))
            wide = round(3.4*math.sin(math.pi*z/44)**.65)
            for x in range(mid-wide, mid+wide+1):
                color = rng.choice(((30, 43, 80), (34, 46, 86), (36, 49, 91)))
                if wide > 1 and abs(x-mid) < wide and rng.randrange(30) == 0:
                    color = (150, 177, 204)
                core.box(x, 4, z, 1, 1, 1, color)
            for side, part in ((-1, west), (1, east)):
                edge = mid+side*(wide+1)
                part.box(edge, 3, z, 1, 3, 1, (165, 194, 215))
                part.box(edge+side, 3, z, 1, 3, 1, (104, 113, 177))
                if 5 < z < 39 and z%12 in range(3, 9):
                    part.box(edge+2*side, 4, z, 1, 2, 1, (81, 80, 139))
    return {"night": core, "west": west, "east": east}


def crane():
    # A narrow neck, the broken V of its wings, and two trailing legs.
    bird = Cub(37, 3, 21)
    joints = [(1, 17), (8, 14), (15, 8), (20, 9), (26, 16),
              (34, 19), (25, 8), (28, 12), (34, 12), (36, 11),
              (10, 5), (4, 4), (12, 2)]
    for a, b in ((0,1),(1,2),(2,3),(3,4),(4,5),(3,6),(6,7),
                 (7,8),(8,9),(2,10),(10,11),(2,12)):
        x,z = joints[a]
        tx,tz = joints[b]
        count = max(abs(tx-x), abs(tz-z))
        for i in range(2, count, 3):
            bird.box(round(x+(tx-x)*i/count),1,round(z+(tz-z)*i/count),
                     1,1,1,(101,136,177))
    for i,(x,z) in enumerate(joints):
        bird.box(x,0,z,1,3,1,(235,224,185) if i in (2,8) else (194,211,222))
        if i in (1,2,4,7):
            bird.box(x-1,1,z,3,1,1,(152,188,212))
            bird.box(x,1,z-1,1,1,3,(197,216,225))
    return bird


def wind_chord():
    rate = 22050
    samples = [0.] * (rate*3)
    for start, hz, gain in ((0.03, 740., .19), (.27, 1108.73, .13), (.74, 987.77, .095)):
        for i in range(int(2.16*rate)):
            t = i/rate
            envelope = (1-math.exp(-t*36))*math.exp(-t*3.0)
            fundamental = 2*math.pi*hz*t
            tone = math.sin(fundamental)+.27*math.sin(fundamental*2.007)*math.exp(-t*2)
            samples[i+round(start*rate)] += gain*envelope*tone
    destination = runtime_path("lantern-vale")/"assets/db/data2.db/windglass-chord.wav"
    destination.parent.mkdir(parents=True, exist_ok=True)
    with wave.open(str(destination), "wb") as out:
        out.setparams((1, 2, rate, 0, "NONE", "not compressed"))
        out.writeframes(array("h", (round(s*32767) for s in samples)).tobytes())


if __name__ == "__main__":
    models = runtime_path("zz-nova-fieldcraft")/"models"
    models.mkdir(parents=True, exist_ok=True)
    for name, part in {**sky_glass(), "crane": crane()}.items():
        part.save(models, "windglass-"+name, "z"*43+"-")
    wind_chord()
