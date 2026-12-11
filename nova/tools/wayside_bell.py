"""Rebuild the casting, braided pull and modal toll for a market ward's roadside bell."""
from array import array
import math
import wave

from asset_paths import runtime_path
from fieldcraft_models import cub


def casting(x, y, z):
    radius = math.hypot(x, y)
    weave = int((x + y + z) % 4)
    if z < 12:
        # The oblong handle joins the braid at the top. A dark core separates the three strands.
        d = math.hypot(x / 2.8, (z - 6) / 5.5)
        if abs(y) <= 1 and .58 <= d <= 1.16:
            return ((162, 116, 68), (193, 151, 90), (150, 104, 62), (176, 133, 78))[weave]
    if 10 <= z <= 42 and radius <= (2.3 if z in (12, 13, 16, 17) else 1.6):
        return ((178, 140, 88), (127, 94, 56), (206, 166, 102), (164, 123, 75))[weave]
    if 38 <= z <= 65:
        ball = radius ** 2 + ((z - 42) * .8) ** 2
        if ball < 11 or radius <= 1.2:
            return (85 + weave * 3, 76 + weave * 3, 63 + weave * 2)
    if 44 <= z <= 68:
        # Sound bow, flared lip, waisted barrel and shallow shoulder. The underside is hollow.
        contours = ((44, 15), (46, 16.4), (48, 15.5), (50, 13), (55, 10),
                    (59, 8.7), (62, 8.4), (65, 7.5), (67, 5.6), (68, 3))
        for (za, ra), (zb, rb) in zip(contours, contours[1:]):
            if za <= z <= zb:
                outer = ra + (rb - ra) * (z - za) / (zb - za)
                break
        if max(0, outer - (2.15 if z < 66 else 5.7)) <= radius <= outer:
            colors = {(44, 45): (187, 132, 59), (47,): (181, 126, 57),
                      (50, 51): (111, 104, 68), (59, 63): (183, 133, 67)}
            patina = .5 + .5 * math.sin(math.atan2(y, x) * 5 + z * .11)
            base = (132, 100, 63) if patina < .25 else (151, 109, 60)
            if 55 <= z <= 57 and (int((math.atan2(y, x) + math.pi) * 4) % 4 == 1):
                base = (104, 120, 89)
            for band, color in colors.items():
                if z in band:
                    base = color
                    break
            shade = int((x * .25 - y * .18) + (weave - 1) * 1.4)
            return tuple(max(1, min(250, channel + shade)) for channel in base)
    if 67 <= z <= 74:
        for center in (-4, 4):
            loop = math.hypot((x - center) / 3.3, (z - 70.4) / 3.5)
            if abs(y) <= 1 and .48 <= loop <= 1.2:
                return (88 + weave * 3, 79 + weave * 3, 69 + weave * 2)
        if z == 74 and abs(x) <= 4 and abs(y) <= 1:
            return (72, 70, 64)


def peal():
    rate = 22050
    duration = 4.5
    modes = ((122.2, .22, 2.0), (245.1, .44, 1.8), (296.0, .29, 1.4),
             (367.8, .21, 1.4), (487.6, .24, 1.25), (721.3, .13, .78),
             (1051.0, .095, .51), (1527, .045, .32))
    signal = array("h")
    for frame in range(round(duration * rate)):
        t = frame / rate
        value = sum(a * math.exp(-t / decay) * math.sin(math.tau * frequency * t)
                    for frequency, a, decay in modes)
        value += .14 * math.exp(-t * 55) * math.sin(math.tau * (860 + 9 * math.sin(320*t)) * t)
        value *= min(1, t / .004) * min(1, (duration-t) / .17)
        signal.append(round(value * 14500))
    path = runtime_path("lantern-vale")/"assets/db/data2.db/waybell-peal.wav"
    with wave.open(str(path), "wb") as out:
        out.setparams((1, 2, rate, 0, "NONE", "not compressed"))
        out.writeframes(signal.tobytes())


if __name__ == "__main__":
    cub("z"*30 + "-waybell.cub", (35, 35, 75), casting)
    peal()
