"""Make the single breath used by a traveler's carved reed pipe."""
from array import array
import math
import random
import wave

from asset_paths import runtime_path


def reed_voice():
    rate = 22050
    random_breath = random.Random(417)
    samples = array("h")
    phase = breath = 0.
    for i in range(round(.34*rate)):
        t = i/rate
        pressure = (1-math.exp(-t*112))*math.exp(-max(0.,t-.14)*22)
        end = min(1., (.34-t)/.035)
        pitch = 678.*(1-.028*math.exp(-t*32)+.0027*math.sin(t*29))
        phase += 2*math.pi*pitch/rate
        breath = .61*breath+.39*random_breath.uniform(-1,1)
        voice = math.sin(phase)+.22*math.sin(2*phase+.19)+.14*math.sin(3*phase)
        samples.append(round(32767*.35*pressure*end*(voice+.16*breath)))
    path = runtime_path("lantern-vale")/"assets/db/data2.db/field-reed-note.wav"
    path.parent.mkdir(parents=True, exist_ok=True)
    with wave.open(str(path), "wb") as out:
        out.setparams((1, 2, rate, 0, "NONE", "not compressed"))
        out.writeframes(samples.tobytes())


if __name__ == "__main__":
    reed_voice()
