"""Author three short mono spatial samples for the actual rural household work strokes."""
from array import array
from math import exp, pi, sin
from pathlib import Path
from random import Random
import wave

from asset_paths import runtime_path


def write(folder, name, duration, peak, synthesis, seed):
    rate = 32000
    noise = Random(seed)
    frames = []
    prior = 0.0
    for frame in range(round(duration * rate)):
        t = frame / rate
        grain = noise.uniform(-1, 1)
        high = grain - prior
        prior = grain
        sample = synthesis(t, grain, high) * min(1, t / .0015, (duration-t)/.006)
        frames.append(sample)
    level = peak / max(abs(sample) for sample in frames)
    pcm = array("h", (round(32767 * level * sample) for sample in frames))
    with wave.open(str(folder / name), "wb") as out:
        out.setparams((1, 2, rate, 0, "NONE", "not compressed"))
        out.writeframes(pcm.tobytes())


def mode(t, hz, life):
    return sin(2*pi*hz*t) * exp(-t/life)


def hoop(t, grain, high):
    # The mallet lands dead first. The wet staves and thin hoop answer at different rates.
    contact = high * exp(-t/.004) * .50
    shell = .37*mode(t,238,.044) + .23*mode(t,379,.030) + .11*mode(t,682,.025)
    band = .14*mode(t,1133,.078) + .065*mode(t,1776,.047)
    return contact + shell + band


def iron(t, grain, high):
    bite = high * exp(-t/.0036) * .68
    return bite + sum(gain*mode(t,hz,life) for hz,life,gain in
                      ((584,.109,.27), (886,.151,.31), (1441,.114,.22),
                       (2213,.082,.14), (2770,.047,.08), (3817,.028,.04)))


def linen(t, grain, high):
    # Two imperfect pulls, with a low board tick as the worker turns the fold.
    pull = .19*exp(-((t-.042)/.028)**2) + .145*exp(-((t-.138)/.035)**2)
    weave = .67 + .18*sin(2*pi*62*t) + .1*sin(2*pi*101*t)
    return (high*.24 + grain*.38)*pull*weave + .025*mode(t,361,.021)


if __name__ == "__main__":
    folder = runtime_path("zzz-nova-motion") / "assets" / "db" / "data2.db"
    folder.mkdir(parents=True, exist_ok=True)
    write(folder, "nova-coopers-hoop.wav", .34, .65, hoop, 274)
    write(folder, "nova-smiths-face.wav", .55, .71, iron, 733)
    write(folder, "nova-linen-fold.wav", .235, .40, linen, 192)
