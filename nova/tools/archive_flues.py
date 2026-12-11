"""Render the two Archive flue ranks and their closing wind chest as mono PCM."""
import argparse
from array import array
import math
from pathlib import Path
import random
import sys
import wave

RATE = 22050
NOTES = {
    "archive-bass-flue.wav": (130.81, .87, False),
    "archive-treble-flue.wav": (349.23, .72, False),
    "archive-reed-backwash.wav": (196.0, .76, True),
}


def voice(pitch, seconds, closing):
    rng = random.Random(round(pitch * 100))
    out = array("h")
    phase = 0.0
    breath = 0.0
    for index in range(round(seconds * RATE)):
        t = index / RATE
        progress = t / seconds
        breath = .84 * breath + .16 * rng.uniform(-1, 1)
        frequency = pitch * (1 + .0034 * math.sin(2 * math.pi * 4.1 * t))
        if closing:
            frequency *= .84 + .33 * math.exp(-4.2 * progress)
        else:
            frequency *= 1 - .018 * math.exp(-t * 38)
        phase += 2 * math.pi * frequency / RATE
        envelope = min(1.0, t / (.026 if closing else .115))
        envelope *= min(1.0, (seconds - t) / (.27 if closing else .20))
        drone = math.sin(phase) + .23 * math.sin(2 * phase + .12)
        drone += (.12 if pitch < 200 else .19) * math.sin(3 * phase)
        if closing:
            joint = .36 * math.sin(phase * 1.49) * math.exp(-5 * progress)
            tone = (drone * .48 + joint + breath * .85) * math.exp(-2.0 * progress)
        else:
            chiff = breath * (.21 + .95 * math.exp(-t * 19))
            tone = drone * .61 + chiff
        out.append(round(18500 * envelope * max(-1.0, min(1.0, tone))))
    if sys.byteorder != "little":
        out.byteswap()
    return out.tobytes()


def founders_bell():
    """An open bronze bell with a minor-third tierce and fading upper partials."""
    seconds = 2.12
    ringing = ((122.5, .36, 1.6), (245, .29, 1.25), (291.36, .16, 1.65),
               (367.1, .14, 2.2), (492.3, .19, 2.7), (681.6, .09, 3.8),
               (1150, .06, 5.2), (1717, .04, 7.2))
    samples = array("h")
    for i in range(round(seconds * RATE)):
        t = i / RATE
        tone = sum(gain * math.exp(-decay * t) * math.sin(2 * math.pi * frequency * t)
                   for frequency, gain, decay in ringing)
        strike = .12 * math.sin(2 * math.pi * 2483 * t) * math.exp(-85 * t)
        envelope = min(1, t / .004, (seconds - t) / .19)
        samples.append(round(22000 * envelope * (tone + strike)))
    if sys.byteorder != "little":
        samples.byteswap()
    return samples.tobytes()


def turning_leaves():
    """Three thin leaves lifted, brushed across one another, then set on oak."""
    rng = random.Random(0x50415045)
    out = array("h")
    previous = low = 0.
    for i in range(round(.94 * RATE)):
        t = i / RATE
        white = rng.uniform(-1., 1.)
        low = .73 * low + .27 * white
        texture = .68 * (white - previous) + .32 * low
        previous = white
        rustle = sum(gain * math.exp(-((t-peak)/width)**2)
                     for peak,width,gain in ((.12,.050,.33),(.31,.083,.48),(.49,.064,.35)))
        contact = max(0., t-.66)
        board = (math.sin(2*math.pi*152*contact)+.45*math.sin(2*math.pi*298*contact))
        board *= .27 * math.exp(-contact*34) * min(1.,contact*310)
        fade = min(1., t/.014, (.94-t)/.045)
        out.append(round(26500 * fade * (texture*rustle + board)))
    if sys.byteorder != "little":
        out.byteswap()
    return out.tobytes()


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("directory", type=Path)
    parser.add_argument("--check", action="store_true")
    parser.add_argument("--old-flues-only", action="store_true")
    parser.add_argument("--witness", action="store_true", help="include the final register's turning leaves")
    args = parser.parse_args()
    if not args.check:
        args.directory.mkdir(parents=True, exist_ok=True)
    names = tuple(NOTES) if args.old_flues_only else (*NOTES, "archive-founders-bell.wav")
    if args.witness:
        names += ("archive-turning-leaves.wav",)
    for name in names:
        path = args.directory / name
        if name == "archive-turning-leaves.wav":
            pcm=turning_leaves()
        elif name == "archive-founders-bell.wav":
            pcm=founders_bell()
        else:
            pcm=voice(*NOTES[name])
        if args.check:
            with wave.open(str(path), "rb") as clip:
                assert (clip.getframerate(), clip.getnchannels(), clip.getsampwidth()) == (RATE, 1, 2)
                assert clip.readframes(clip.getnframes()) == pcm
        else:
            with wave.open(str(path), "wb") as clip:
                clip.setparams((1, 2, RATE, 0, "NONE", "not compressed"))
                clip.writeframes(pcm)
    if args.old_flues_only:
        print("Three Archive pipe voices verified")
        return
    print(f"{len(names)} Archive recordings verified" if args.check else f"Wrote {len(names)} Archive recordings")


if __name__ == "__main__":
    main()
