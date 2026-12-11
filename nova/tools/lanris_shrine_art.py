"""Carve the votive stones and the eye of Lanris at Alpha voxel pitch."""
import math
import struct
import wave

from asset_paths import runtime_path

from grove_models import Cub

MODELS = runtime_path("zz-nova-fieldcraft") / "models"
BASALT = (66, 75, 77)
EDGE = (103, 119, 109)
DARK = (42, 51, 53)
MOSS = (86, 112, 76)
BARK = (98, 79, 59)
COPPER = (147, 100, 58)
PATINA = (85, 139, 111)
AMBER = (214, 161, 80)
JADE = (75, 168, 129)
PALE = (159, 218, 167)


def eye(stone, x, y, z, lit):
    """An eight-stepped open socket with a spindle suspended in the middle."""
    for column, low, high in ((0, 2, 3), (1, 1, 4), (2, 0, 5), (3, 0, 5),
                              (4, 0, 5), (5, 0, 5), (6, 1, 4), (7, 2, 3)):
        stone.box(x + column, y, z + low, 1, 1, high - low + 1, DARK)
        stone.box(x + column, y + 1, z + low, 1, 1, 1, COPPER)
        stone.box(x + column, y + 1, z + high, 1, 1, 1, PATINA)
    if lit:
        stone.box(x + 2, y + 1, z + 2, 4, 1, 2, JADE)
        stone.box(x + 3, y + 2, z + 1, 2, 1, 4, PALE)
        stone.box(x + 4, y + 3, z + 2, 1, 1, 2, AMBER)


def votive(lit):
    m = Cub(22, 16, 26)
    m.cross_section(1, 1, 0, 20, 14, 2, DARK)
    m.cross_section(2, 2, 2, 18, 12, 2, EDGE)
    m.cross_section(4, 3, 4, 14, 10, 4, BASALT)
    m.cross_section(5, 4, 8, 12, 8, 9, DARK)
    m.cross_section(4, 3, 16, 14, 10, 5, BASALT)
    m.cross_section(5, 4, 21, 12, 8, 2, EDGE)
    # Each upper horn has its own fracture and lichen instead of a flat crown.
    m.box(4, 5, 21, 3, 5, 3, BASALT)
    m.box(4, 6, 24, 2, 3, 2, MOSS)
    m.box(15, 5, 21, 3, 5, 2, BASALT)
    m.box(16, 6, 23, 2, 3, 1, EDGE)
    # The near post broke below its partner. Slipped ribs cut across the lower plinth.
    for x, z, width in ((3, 3, 4), (6, 4, 4), (12, 3, 3), (16, 2, 4)):
        m.box(x, 13, z, width, 1, 1, MOSS)
    m.box(3, 10, 6, 2, 3, 4, BASALT)
    m.box(4, 10, 10, 2, 3, 3, EDGE)
    m.box(16, 9, 6, 2, 3, 6, BASALT)
    m.box(16, 11, 11, 1, 2, 4, MOSS)
    m.box(7, 12, 21, 3, 1, 1, MOSS)
    m.box(8, 12, 19, 1, 1, 2, MOSS)
    m.box(13, 12, 15, 2, 1, 1, EDGE)
    eye(m, 7, 12, 15, lit)
    for x, y, height in ((4, 5, 8), (15, 8, 11), (6, 2, 12), (12, 2, 6)):
        m.box(x, y, 4, 2, 2, height, BARK)
        m.box(x - 1, y, 3, 3, 3, 2, BARK)
        m.box(x, y + 1, height + 3, 1, 2, 2, MOSS)
    for x, z in ((5, 11), (6, 10), (7, 9), (8, 8), (12, 8), (13, 9), (14, 10)):
        m.box(x, 11, z, 2, 2, 2, PATINA if lit else EDGE)
    m.box(6, 3, 18, 8, 1, 1, EDGE)
    m.box(8, 2, 16, 3, 2, 3, BASALT)
    return m


def cradle():
    m = Cub(15, 12, 17)
    m.cross_section(2, 1, 0, 11, 9, 2, BASALT)
    m.cross_section(3, 2, 2, 9, 8, 2, COPPER)
    m.cross_section(4, 3, 4, 7, 6, 2, DARK)
    # Low inward-facing clamps leave a dark, visibly empty impression.
    for x, inner, tint in ((2, 3, AMBER), (11, 10, PATINA)):
        m.box(x, 3, 4, 2, 4, 3, COPPER)
        m.box(inner, 3, 7, 2, 3, 1, tint)
    m.box(4, 8, 4, 7, 2, 1, PATINA)
    m.box(6, 9, 3, 3, 1, 1, AMBER)
    return m


def effigy():
    m = cradle()
    m.cross_section(3, 3, 6, 9, 6, 6, COPPER)
    for x, z, height in ((1, 7, 3), (2, 10, 3), (3, 13, 3), (11, 6, 4), (12, 10, 3)):
        m.box(x, 4, z, 2, 3, height, PATINA)
    m.box(4, 4, 14, 2, 3, 3, AMBER)
    m.box(10, 4, 13, 2, 3, 2, AMBER)
    # The long fingers of a seated votary enclose its ember. One cuff is chipped.
    m.cross_section(1, 5, 3, 4, 5, 3, COPPER)
    m.cross_section(10, 5, 3, 4, 5, 3, COPPER)
    m.box(1, 7, 4, 3, 3, 1, AMBER)
    m.box(11, 8, 4, 2, 2, 1, PATINA)
    m.box(2, 7, 8, 2, 3, 4, COPPER)
    m.box(10, 8, 8, 3, 2, 2, PATINA)
    m.box(4, 6, 12, 6, 2, 2, PATINA)
    m.box(5, 7, 13, 4, 1, 2, AMBER)
    eye(m, 3, 8, 6, True)
    m.box(5, 2, 8, 5, 1, 3, PATINA)
    m.box(7, 1, 7, 1, 1, 5, AMBER)
    return m


def threshold(opened):
    m = Cub(30, 8, 28)
    for x, high in ((1, 24), (23, 22)):
        m.cross_section(x - 1, 0, 0, 8, 8, 3, DARK)
        m.cross_section(x, 1, 3, 6, 6, high - 3, BASALT)
        m.box(x + 1, 6, 5, 2, 1, high - 8, EDGE)
        m.box(x + 3, 6, 6, 1, 1, 4, PATINA)
        m.box(x, 1, 2, 2, 2, 5, BARK)
        m.box(x + 1, 1, 6, 2, 2, 4, BARK)
    for x, z, width in ((4, 21, 5), (7, 23, 5), (11, 24, 9), (18, 23, 5), (22, 21, 4)):
        m.box(x, 2, z, width, 4, 3, BASALT)
        m.box(x, 5, z + 2, width, 1, 1, MOSS)
    for x, height in ((8, 3), (13, 6), (19, 4)):
        m.box(x, 4, 24 - height, 1, 1, height, BARK)
        m.box(x, 5, 24 - height, 1, 1, 1, PALE if opened else COPPER)
    # The old taproots cross at a bronze knot above knee height. After
    # unbinding, the stubs split at each jamb and the whole advance is clear.
    for x, z in ((4, 7), (6, 8), (22, 14), (24, 15)):
        m.box(x, 5, z, 3, 2, 2, BARK)
    if opened:
        m.box(8, 5, 8, 1, 2, 1, COPPER)
        m.box(22, 6, 13, 1, 1, 1, COPPER)
    else:
        for x, z in ((8, 9), (10, 9), (12, 10), (14, 11),
                     (16, 11), (18, 12), (20, 13)):
            m.box(x, 5, z, 3, 2, 2, BARK)
        for x, z in ((8, 17), (11, 16), (13, 14), (15, 12), (17, 10), (19, 8)):
            m.box(x, 4, z, 3, 2, 2, MOSS)
        m.box(14, 6, 10, 3, 2, 4, COPPER)
        m.box(15, 7, 11, 1, 1, 2, DARK)
    m.cross_section(13, 1, 22, 5, 6, 5, EDGE)
    m.box(14, 6, 23, 3, 1, 3, JADE if opened else DARK)
    return m


def ring_of_the_returned_eye():
    # Copper against slate, then the higher ring as the votive swings into place.
    sample_rate = 22050
    partials = ((281.4, .27, 1.8), (440.1, .20, 2.4), (684.0, .12, 3.6),
                (1113.6, .09, 6.3), (1788.0, .045, 10.8))
    target = runtime_path("lantern-vale") / "assets" / "db" / "data2.db" / "lanris-eye.wav"
    target.parent.mkdir(exist_ok=True, parents=True)
    frames = bytearray()
    for frame in range(int(2.6 * sample_rate)):
        t = frame / sample_rate
        signal = 0.0
        for onset, pitch, weight in ((.07, .76, .62), (.30, 1.0, .80)):
            age = t - onset
            if age < 0:
                continue
            attack = min(1.0, age / .012)
            for frequency, volume, decay in partials:
                signal += weight * attack * volume * math.exp(-decay * age) * math.sin(math.tau * frequency * pitch * age)
        signal *= min(1.0, (2.6 - t) / .24)
        frames.extend(struct.pack("<h", round(29000 * signal)))
    with wave.open(str(target), "wb") as output:
        output.setparams((1, 2, sample_rate, 0, "NONE", "not compressed"))
        output.writeframes(frames)


def main():
    MODELS.mkdir(exist_ok=True, parents=True)
    for name, model in (("socket", votive(False)), ("restored", votive(True)),
                        ("effigy", effigy()), ("bound", threshold(False)),
                        ("open", threshold(True)), ("cradle", cradle())):
        model.save(MODELS, name, prefix="z" * 102 + "-lanris-")
    ring_of_the_returned_eye()


if __name__ == "__main__":
    main()
