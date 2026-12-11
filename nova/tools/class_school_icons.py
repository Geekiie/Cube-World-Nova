"""Draw the ten school arts and the two Runekeeper specialisations as Alpha skill icons.

Alpha's own ability icons (data3.db: smash.png, fireball.png, intercept.png ...) are
14x14 pixels: a full square of one saturated colour that brightens from the corners
toward the centre, and one bold glyph about eight pixels tall with a one-pixel black
outline, flat bright fills (white steel, orange fire, blue water) and a pale halo of
the background colour where it moves. Specialisation icons are 20x20 with a two-tone
vignette. The backgrounds below are fitted to the owned Alpha icons (corner colour
plus a linear rise per pixel toward the centre); every glyph is drawn pixel by pixel
on that grid.

Run without arguments to write into overrides/wollay-combat/assets/db/data3.db.
"""
import math
import sys
from pathlib import Path
from PIL import Image

OUT = Path(__file__).resolve().parents[1] / "overrides" / "wollay-combat" / "assets" / "db" / "data3.db"

# Fitted from Alpha's icons: channel = a + b * distance from the centre (pixels).
FAMILIES = {
    "blue":   ((16, -1.93), (153, -8.34), (253, 0.26)),    # smash, cyclone, swiftness
    "purple": ((130, -1.73), (88, -9.97), (251, 0.53)),   # fireball, block, charge-shoot
    "red":    ((229, 2.63), (150, -12.49), (36, -2.86)),  # slam, jab, fire-shock
    "cyan":   ((95, -9.92), (238, -9.75), (250, 0.58)),   # intercept, sneak, mana-shield
    "green":  ((250, -17.83), (254, -3.22), (8, -0.8)),   # climbing, pet-riding
}
# Corner -> centre pairs of the 20x20 specialisation vignettes (rogue-ninja, ranger-scout).
SPEC = {"cyan": ((0, 112, 252), (0, 196, 236)), "green": ((6, 150, 55), (150, 230, 16))}

INK = (0, 0, 0)
COMMON = {
    "k": INK, "W": (255, 255, 255), "w": (214, 214, 220), "g": (156, 152, 160), "d": (98, 92, 104),
    "Y": (255, 244, 130), "O": (255, 161, 0), "R": (255, 95, 0), "o": (255, 123, 0),
}


def background(family, x, y, size=14):
    if size == 14:
        d = math.hypot(x - 6.5, y - 6.5)
        return tuple(max(0, min(255, round(a + b * max(d, .7)))) for a, b in FAMILIES[family])
    edge, centre = SPEC[family]
    t = min(1.0, math.hypot(x - 9.5, y - 9.5) / 13.4) ** 1.2
    return tuple(round(c + (e - c) * t) for e, c in zip(edge, centre))


def mix(a, b, t):
    return tuple(round(p + (q - p) * t) for p, q in zip(a, b))


def draw(family, rows, palette=None, size=14):
    assert len(rows) == size, (family, len(rows))
    pal = dict(COMMON)
    pal.update(palette or {})
    image = Image.new("RGBA", (size, size))
    for y, row in enumerate(rows):
        assert len(row) == size, (row, len(row))
        for x, ch in enumerate(row):
            bg = background(family, x, y, size)
            if ch == ".":
                c = bg
            elif ch == "h":      # pale halo / motion trail of the background colour
                c = mix(bg, (255, 255, 255), .38)
            elif ch == "H":
                c = mix(bg, (255, 255, 255), .66)
            elif ch == "s":      # soft shadow under the glyph
                c = mix(bg, INK, .3)
            else:
                c = pal[ch]
            image.putpixel((x, y), c + (255,))
    return image


ICONS = {
    # Warrior / Berserker: drive a stone fist through a line of enemies.
    "rock-fist": ("red", [
        "..............",
        "..............",
        "......kkkk....",
        ".....kwwwwk...",
        ".hhh.kkwwwwk..",
        ".....kwkwwgwk.",
        ".hhhhkwwwwgwk.",
        ".....kkwwgggk.",
        ".hhh.kdkkgggk.",
        ".....kddkdggk.",
        "......kkddddk.",
        ".......sskkk..",
        "..............",
        "..............",
    ], {"w": (204, 198, 192), "g": (150, 140, 136), "d": (104, 96, 94)}),
    # Warrior / Guardian: a war horn that calls enemies in.
    "heroic-shout": ("blue", [
        "..............",
        "..............",
        "..........kk..",
        "........kkYk.h",
        ".......kYYOk..",
        "..kk..kYYOOkh.",
        ".kYYkkYOOOOk.h",
        ".kOOOOOOOORk.h",
        "..kk..kOORRkh.",
        ".......kORRk..",
        "........kkRk.h",
        "..........kk..",
        "..............",
        "..............",
    ]),
    # Ranger / Sniper: a rooted vine winds up an arrow.
    "entangle": ("purple", [
        "......kk......",
        ".....kWWk.....",
        "....kWWWWk....",
        "....kkWWkk....",
        "..kkkkWWkkkk..",
        ".kGGGGGGGGGGk.",
        "..kkkkWWkkLLk.",
        ".....kWWk.kk..",
        "..kkkkWWkkkk..",
        ".kGGGGGGGGGGk.",
        "..kkkkWWkkkk..",
        ".....kWWk.....",
        "....kgkkgk....",
        "...kgk..kgk...",
    ], {"G": (60, 210, 20), "L": (170, 255, 90), "g": (232, 194, 120)}),
    # Ranger / Scout: a thrown snare loop, with a burst of speed.
    "running-snare": ("cyan", [
        "..............",
        "...........kk.",
        "..........kYk.",
        ".........kYk..",
        "....kkkkkYk...",
        "...kYYYYYYk...",
        "..kYkkkkkkYk..",
        "hhkYk.....kYk.",
        "..kYk.....kYk.",
        "hhkOk.....kOk.",
        "...kOk...kOk..",
        "hh..kOOOOOk...",
        ".....kkkkk....",
        "..............",
    ], {"Y": (244, 210, 140), "O": (196, 132, 64)}),
    # Mage / Fire: a glowing cuff of hot iron.
    "cinder-bind": ("purple", [
        "..............",
        "......kk......",
        ".....kYYk.....",
        "....kYOOYk....",
        "...kkOkkOkk...",
        "..kYOk..kOYk..",
        "..kOk....kOk..",
        "..kOk....kOk..",
        ".kRROk..kORRk.",
        ".kRRROkkORRRk.",
        "..kRRRRRRRRk..",
        "...kkRRRRkk...",
        ".....kkkk.....",
        "..............",
    ]),
    # Mage / Water: frost shards close round one foe.
    "rime-bind": ("red", [
        "..............",
        "......kk......",
        ".....kWck.....",
        "..k..kWck..k..",
        ".kWk.kccBk.kWk",
        ".kcBkkccBkkcBk",
        ".kcBkkcBBkkcBk",
        "..kBBkcBBkBBk.",
        "..kkkkkkkkkk..",
        ".kWWWWWWWWWck.",
        ".kccccccccBBk.",
        "..kkkkkkkkkk..",
        "..............",
        "..............",
    ], {"c": (106, 200, 255), "B": (0, 110, 226)}),
    # Rogue / Assassin: leap behind and stab, four times.
    "assassinate": ("red", [
        "......kk......",
        ".....kOOk.....",
        "....kkkkkk....",
        "......kk......",
        ".h...kWWk...h.",
        ".hh..kWWk..hh.",
        "..h..kWWk..h..",
        ".hh..kWWk..hh.",
        ".h...kWwk...h.",
        ".....kWwk.....",
        "......kwk.....",
        "......kk......",
        "......k.......",
        "..............",
    ], {"O": (214, 156, 71), "w": (200, 200, 206)}),
    # Rogue / Ninja: a kunai pins a shadow to the ground.
    "shadow-bind": ("cyan", [
        "......kk......",
        ".....kHHk.....",
        ".....kHHk.....",
        "......kk......",
        ".....kddk.....",
        "......kk......",
        ".....kWWk.....",
        ".....kWwk.....",
        ".....kWwk.....",
        "......kk......",
        "..kpppkkpppk..",
        ".kpPPPPPPPPpk.",
        "..kkpppppkkk..",
        "....kkkkk.....",
    ], {"P": (40, 18, 82), "p": (104, 64, 168), "H": (190, 190, 200), "w": (190, 190, 200)}),
    # Runekeeper / Warden: a stone ward with its rune lit.
    "stoneward": ("blue", [
        "..............",
        "..h........h..",
        "...kkkkkkkk...",
        "...kwwwwwwk...",
        ".h.kwwcwwwk.h.",
        "...kwcCcwwk...",
        "...kwwcwwgk...",
        "...kgwcwggk...",
        ".h.kggcgggk.h.",
        "....kgggdk....",
        ".....kddk.....",
        "..h...kk...h..",
        "..............",
        "..............",
    ], {"w": (210, 206, 198), "g": (156, 150, 146), "d": (110, 104, 104), "c": (60, 240, 255), "C": (230, 255, 255)}),
    # Runekeeper / Seer: a rune links one foe to a wounded friend.
    "guiding-rune": ("green", [
        "..........kk.k",
        ".........kRRkR",
        ".........kRRRk",
        "..........kRk.",
        ".....kkkk..k..",
        "....kTTTTk.h..",
        "...kTkkTTTkh..",
        "...kTTkTTTk...",
        "..hkTTkkTTk...",
        ".h.kTTTTkTk...",
        "h...kTTTTk....",
        ".....kkkk.....",
        "......ss......",
        "..............",
    ], {"T": (40, 226, 186), "R": (255, 40, 60)}),
}

SPECS = {
    # Twenty-pixel silhouettes beside Alpha's warrior-guardian / rogue-ninja art.
    "runekeeper-warden": ("cyan", [
        "....................",
        "....................",
        ".......kkkkkk.......",
        "......kkkkkkkk......",
        "....kkkkkkkkkkkk....",
        "...kkkkkkkkkkkkkk...",
        "...kkkkkkkCCkkkkkk..",
        "...kkkkkkCkkCkkkkk..",
        "...kkkkkkkCCkkkkkk..",
        "...kkkkkkkCCkkkkkk..",
        "...kkkkkkCkkCkkkkk..",
        "....kkkkCkkkkCkkk...",
        "....kkkkkkkkkkkk....",
        ".....kkkkkkkkkk.....",
        "......kkkkkkkk......",
        ".......kkkkkk.......",
        "........kkkk........",
        ".........kk.........",
        "....................",
        "....................",
    ], {"C": (255, 255, 60)}),
    "runekeeper-seer": ("green", [
        "....................",
        "....................",
        "........kkkk........",
        ".......kkkkkk.......",
        "......kkkkkkkk......",
        ".....kkkYkkYkkk.....",
        ".....kkkYkkYkkk.....",
        "......kkkkkkkk......",
        ".......kkkkkk.......",
        "...kk...kkkk...kk...",
        "...kkkkkkkkkkkkkk...",
        "....kkkkkkkkkkkk....",
        ".....kkkkkkkkkk.....",
        "......kkkkkkkk......",
        "......kkkkkkkk......",
        ".....kkk....kkk.....",
        ".....kk......kk.....",
        "....kkk......kkk....",
        "....................",
        "....................",
    ], {"Y": (255, 255, 60)}),
}

NAMES = tuple(ICONS)


def generate(directory):
    directory.mkdir(parents=True, exist_ok=True)
    for name, (family, rows, *pal) in ICONS.items():
        draw(family, rows, pal[0] if pal else None).save(directory / ("school-" + name + ".png"))
    for name, (family, rows, pal) in SPECS.items():
        draw(family, rows, pal, 20).save(directory / (name + ".png"))


if __name__ == "__main__":
    generate(Path(sys.argv[1]) if len(sys.argv) > 1 else OUT)
