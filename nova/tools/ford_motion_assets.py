"""Original voxel motion parts and contact sounds for the ford weapon arts."""
from array import array
import math
import random
import wave
from pathlib import Path

from asset_paths import runtime_path
from grove_models import Cub


def cutting_front():
    model = Cub(12, 16, 29)
    colors = [(24, 55, 114), (34, 101, 159), (39, 169, 204), (111, 232, 236), (211, 253, 244)]
    for z in range(29):
        height = (z - 14) / 14
        bow = 3 + round(11 * (1 - height * height))
        thickness = max(1, round(4 * (1 - abs(height) ** 1.65)))
        lean = 2 + round((z / 28) * 6)
        for depth in range(thickness):
            x = lean + (1 if depth > 1 else 0)
            for side in range(-1, 2):
                tint = colors[4 if depth == 0 and side >= 0 else max(0, 3 - depth - abs(side))]
                model.box(x + side, bow - depth, z, 1, 1, 1, tint)
        if z in (4, 7, 19, 23):
            model.box(lean - 1, max(0, bow - thickness - 2), z, 2, 2, 1, colors[1])
    return model


def wedge(kind):
    colors = {
        "sod": ((100, 153, 50), (78, 109, 48), (111, 74, 47), (147, 104, 62)),
        "shale": ((154, 157, 157), (114, 125, 135), (77, 82, 96), (188, 184, 157)),
        "frost": ((219, 241, 243), (156, 194, 214), (99, 126, 143), (184, 222, 225)),
        "sand": ((222, 189, 122), (185, 144, 90), (150, 108, 74), (233, 204, 152)),
    }[kind]
    model = Cub(11, 8, 5)
    for y in range(8):
        start = 0 if 1 < y < 6 else 2
        stop = 10 - (2 if y > 5 else 0)
        for x in range(start, stop):
            top = 2 + int((x + 2*y) % 7 > 3)
            for z in range(1, top+1):
                color = colors[0 if z == top else 1 if z == top - 1 else 2]
                model.box(x, y, z, 1, 1, 1, color)
            if (x + 3*y) % 7 == 1:
                model.box(x, y, 0, 1, 1, 1, colors[3])
    return model


def turning_blade():
    model = Cub(33,33,6)
    for y in range(33):
        for x in range(33):
            dx,dy=x-16,y-16
            angle=math.degrees(math.atan2(-dx,dy))
            if not -129<=angle<=5:
                continue
            fraction=(angle+129)/134
            if angle<-62 and (angle+129)%24>17:
                continue
            depth=14.6+.8*fraction-math.hypot(dx,dy)
            if not 0<=depth<.7+3.8*fraction:
                continue
            z=round(.5+1.8*fraction)
            thickness=1+int(depth>.98 and fraction>.36)
            shade=(215,245,246) if depth<1 else (167,185,197) if depth<2.2 else (103,123,141)
            model.box(x,y,z,1,1,thickness,shade)
    return model


def earth_fault(kind):
    # Each column ends on the sloping upper surface of one broken bed of rock.
    # The displaced living turf and snow each have a distinct cap and underside.
    palettes = {
        "turf": ((92,91,89),(143,135,119),(190,153,93),(109,76,52),(116,156,54)),
        "shale": ((75,83,99),(127,141,151),(177,182,161),(90,99,110),(146,154,157)),
        "snow": ((82,99,119),(137,159,176),(166,185,195),(152,180,203),(222,237,247)),
        "sandstone": ((143,91,65),(195,149,98),(232,188,122),(167,111,74),(221,181,118)),
    }
    base, face, band, underside, cap = palettes[kind]
    model = Cub(14,17,24)
    for x in range(14):
        for y in range(17):
            side = abs(x-6.3)/7
            if side + .36*abs(y-9)/9 > 1.04 or (y<3 and x>7):
                continue
            height = max(3,min(23,round(5+1.04*y-2.8*side+((x//3+y//5)%3))))
            for z in range(height):
                if y<z*.27 or (x+y+z//4)%29==0 and side>.80:
                    continue
                seam = (z-(x//4+y//3))%9
                color = cap if z==height-1 else underside if z>=height-3 else band if seam in (2,3) else face if seam>4 else base
                d=((3*x+7*y+11*z)//5)%9-4
                model.box(x,y,z,1,1,1,tuple(max(1,min(255,c+d)) for c in color))
    return model


def reed_spear():
    model = Cub(5, 32, 5)
    shaft, wrap, edge = (134, 83, 42), (200, 153, 82), (187, 214, 214)
    model.box(2, 1, 2, 1, 26, 1, shaft)
    for y in (3, 4, 12, 14, 22, 23):
        model.box(1, y, 2, 3, 1, 1, wrap)
    for y, half in ((24,1),(25,2),(26,2),(27,2),(28,1),(29,1),(30,0),(31,0)):
        model.box(2-half, y, 2, 1+2*half, 1, 1, (85, 120, 141))
        model.box(2-half, y, 2, 1, 1, 1, edge)
    model.box(2, 24, 3, 1, 5, 1, (137, 167, 179))
    model.box(2, 1, 1, 1, 2, 1, (89, 63, 46))
    return model


def sound(path, kind):
    samples = array("h")
    rng = random.Random({"cut":12,"hammer":45,"splinter":51,"skip":81,"fault":94,"turn":35}[kind])
    duration = {"cut":.36,"hammer":.68,"splinter":.25,"skip":.31,"fault":.83,"turn":.26}[kind]
    rate = 32000
    slow = last = phase = 0.
    for i in range(round(duration * rate)):
        t = i / rate
        n = rng.uniform(-1, 1)
        slow += .075 * (n - slow)
        high = n - last
        last = n
        if kind == "hammer":
            phase += 2*math.pi*(54 + 91 * math.exp(-38*t))/rate
            ring = sum(math.sin(2*math.pi*f*t)*math.exp(-d*t)*v for f,d,v in [(234,11,.12),(479,17,.09),(971,30,.044)])
            gravel = sum(math.exp(-75*(t-onset)) for onset in (.063,.12,.225) if t >= onset)
            v=.60*math.sin(phase)*math.exp(-8.8*t)+ring+.34*slow*math.exp(-8*t)+.065*high*gravel
        elif kind == "turn":
            lift=math.sin(math.pi*t/duration)**1.8
            phase+=2*math.pi*(1070-670*t/duration)/rate
            v=lift*(.33*high+1.60*slow+.065*math.sin(phase))
        elif kind == "fault":
            rumble=math.sin(2*math.pi*(44*t+8*(1-math.exp(-8*t))))*.33*math.exp(-4*t)
            grit=sum(math.exp(-39*(t-k)) for k in (.045,.092,.122,.205,.310,.47) if t>=k)
            v=rumble+.26*high*grit+1.85*slow*math.exp(-4.8*t)*(1-math.exp(-23*t))
        elif kind == "cut":
            phase += 2*math.pi*(360-230*t/duration)/rate
            env=(1-math.exp(-70*t))*math.exp(-13*t)
            v=env*(1.15*slow+.14*math.sin(phase))+.12*high*math.exp(-35*t)
        elif kind == "splinter":
            v=.29*high*math.exp(-52*t)+.25*math.sin(2*math.pi*410*t)*math.exp(-37*t)
            if t>.033:v+=.24*slow*math.exp(-29*(t-.033))
        else:
            v=.18*high*math.exp(-29*t)+.20*math.sin(2*math.pi*(600*t-440*t*t))*math.exp(-19*t)+.8*slow*math.exp(-12*t)
        fade=min(1.,t*900.,(duration-t)*45.)
        samples.append(round(30000*max(-1.,min(1.,v*fade))))
    with wave.open(str(path), "wb") as f:
        f.setnchannels(1)
        f.setsampwidth(2)
        f.setframerate(rate)
        f.writeframes(samples.tobytes())


def generate():
    root=runtime_path("zzz-nova-motion")
    models=root/"models"
    models.mkdir(parents=True,exist_ok=True)
    cutting_front().save(models,"01-cutting-front","")
    reed_spear().save(models,"02-reed-spear","")
    turning_blade().save(models,"14-turning-blade","")
    for index,kind in enumerate(("sod","shale","frost","sand"),3):
        wedge(kind).save(models,f"{index:02d}-{kind}-plate","")
    for index,kind in enumerate(("turf","shale","snow","sandstone"),10):
        earth_fault(kind).save(models,f"{index:02d}-{kind}-fault","")
    audio=root/"assets/db/data2.db"
    audio.mkdir(parents=True,exist_ok=True)
    for kind in ("cut","hammer","splinter","skip","fault","turn"):
        sound(audio/f"nova-ford-{kind}.wav",kind)

if __name__=="__main__":
    generate()
