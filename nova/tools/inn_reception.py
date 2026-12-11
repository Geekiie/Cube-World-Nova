"""2.2.222: the inn's reception counter, its key cabinet and the guild hall's front desk.

The player: "the front desk ... doesn't look like a receptionist desk, it just looks like a regular table."
Alpha furniture at seven voxels a block (Alpha's own counter is 6.5): flat oak colours, darker
stiles and rails, a lighter raised panel, brass for the fittings. Every piece fronts model -y (the
customer's side at rotation 0); the keeper stands on the +y side.

- reception desk (InnRooms.h DeskTag, 31 x 8, 4.4 blocks wide): a panelled front with a brass key on
  its middle panel, a top board with a dark front lip, open shelves on the keeper's side; on top the
  open guest ledger with an ink pot and quill, the brass bell for the keeper and a glazed oil lamp.
- key cabinet (InnRooms.h KeyRackTag, 25 x 6, 2.7 blocks tall): cupboard doors below, a shelf, the
  letter cubbies, and the four room keys on hooks with their numbered tags under a cornice.
- guild front desk (TownGuild.h FrontDeskCounter, 21 x 8, the hall's 3-block counter): the same
  carcass with the guild's blue panels, the roll open on the top, a quill, a stack of papers.
"""
import argparse
from pathlib import Path

from asset_paths import runtime_path
from grove_models import Cub

PREFIX = "z" * 10 + "-"
OAK, LIGHT, DARK, LIP = (139, 94, 58), (168, 117, 70), (92, 63, 42), (74, 50, 34)
SHADOW = (58, 41, 30)
BRASS, BRIGHT = (190, 146, 62), (232, 196, 104)
PARCHMENT, FOLD, INK = (226, 204, 152), (178, 150, 102), (52, 48, 56)
LEATHER, RED = (120, 52, 40), (168, 58, 44)
FEATHER, GLASS, FLAME = (238, 236, 226), (246, 208, 136), (255, 236, 170)
GUILD, GUILD_LIGHT = (58, 86, 128), (84, 120, 168)


def carcass(m, w, panel, panel_light, emblem=None):
    """A counter w wide, 8 deep: kick, panelled front, sides, top board at z 8, shelves behind."""
    m.box(1, 1, 0, w - 2, 6, 1, SHADOW)                  # the kick, set back under the front
    m.box(0, 0, 1, w, 8, 7, OAK)                         # the body
    m.box(1, 7, 1, w - 2, 1, 7, SHADOW)                  # the keeper's side is open ...
    m.box(1, 6, 1, w - 2, 1, 7, DARK)
    m.box(1, 7, 4, w - 2, 1, 1, LIGHT)                   # ... with a shelf across it
    for x in range(1, w - 1, 5):                         # ledger stacks on the lower shelf
        m.box(x + 1, 7, 1, 2, 1, 3, (110, 70, 52) if x % 2 else (86, 96, 70))
    # The front: stiles and rails framing raised panels.
    m.box(0, 0, 1, w, 1, 1, DARK)
    m.box(0, 0, 7, w, 1, 1, DARK)
    bays = list(range(0, w - 1, 5))
    for x in bays:
        m.box(x, 0, 1, 1, 1, 7, DARK)
    m.box(w - 1, 0, 1, 1, 1, 7, DARK)
    for x in bays:
        right = min(x + 5, w - 1)
        if right - x >= 3:
            m.box(x + 1, 0, 2, right - x - 1, 1, 5, panel)
            m.box(x + 2, 0, 3, right - x - 3, 1, 3, panel_light)
    if emblem:
        emblem(m, w)
    # The sides, framed the same way.
    for x in (0, w - 1):
        m.box(x, 0, 1, 1, 8, 7, DARK)
        m.box(x, 1, 2, 1, 5, 5, panel)
    # The top board, lighter, with a dark lip that overhangs the front by its own thickness.
    m.box(0, 0, 8, w, 8, 1, LIGHT)
    m.box(0, 0, 8, w, 1, 1, LIP)
    m.box(0, 7, 8, w, 1, 1, OAK)


def brass_key(m, w):
    c = w // 2
    m.box(c - 1, 0, 4, 3, 1, 3, BRIGHT)                  # the bow
    m.box(c, 0, 5, 1, 1, 1, BRASS)
    m.box(c - 5, 0, 5, 4, 1, 1, BRIGHT)                  # the shank
    m.box(c - 5, 0, 4, 1, 1, 1, BRIGHT)                  # the bit
    m.box(c - 3, 0, 4, 1, 1, 1, BRIGHT)


def ledger(m, x, y, w=7, d=5):
    m.box(x, y, 9, w, d, 1, LEATHER)                     # the boards
    m.box(x, y, 9, w, 1, 1, RED)
    m.box(x + 1, y + 1, 10, w // 2 - 1, d - 2, 1, PARCHMENT)
    m.box(x + w // 2 + 1, y + 1, 10, w - w // 2 - 2, d - 2, 1, PARCHMENT)
    m.box(x + w // 2, y + 1, 10, 1, d - 2, 1, FOLD)       # the gutter
    yy = y + d // 2                                      # a line of names on each page
    m.box(x + 1, yy, 10, 2, 1, 1, INK)
    m.box(x + w // 2 + 1, yy, 10, 1, 1, 1, INK)


def quill(m, x, y):
    m.box(x, y, 9, 2, 2, 2, INK)                         # the ink pot
    m.box(x, y, 11, 2, 2, 1, (88, 84, 96))
    m.box(x + 1, y + 1, 12, 1, 1, 2, FEATHER)            # the quill, leaning back
    m.box(x + 1, y + 1, 14, 1, 1, 1, (210, 206, 196))


def reception_desk():
    m = Cub(31, 8, 16)
    carcass(m, 31, OAK, LIGHT, brass_key)
    ledger(m, 5, 2)                                      # the guest book, turned to the guest
    quill(m, 13, 4)
    # The bell: a brass dome on a round foot with its knob.
    m.cross_section(18, 2, 9, 4, 4, 1, BRASS)
    m.cross_section(18, 2, 10, 4, 4, 1, BRIGHT)
    m.box(19, 3, 11, 2, 2, 1, BRIGHT)
    m.box(19, 3, 12, 1, 1, 1, BRASS)
    # The oil lamp: a brass cup, a warm chimney and its flame, a cap and a ring to carry it by.
    m.cross_section(24, 2, 9, 4, 4, 1, BRASS)
    m.box(25, 3, 10, 2, 2, 3, GLASS)
    m.box(25, 3, 11, 1, 1, 1, FLAME)
    m.cross_section(24, 2, 13, 4, 4, 1, BRASS)
    m.box(25, 3, 14, 2, 1, 1, BRASS)
    m.box(25, 3, 15, 2, 1, 1, BRIGHT)
    return m


def key_cabinet():
    m = Cub(25, 6, 19)
    m.box(0, 0, 0, 25, 6, 1, SHADOW)                     # the plinth
    m.box(0, 1, 1, 25, 5, 17, OAK)                       # the carcass
    m.box(0, 5, 1, 25, 1, 17, DARK)                      # the back
    for x in (0, 24):
        m.box(x, 0, 1, 1, 6, 17, DARK)
    # Two cupboard doors below, each a raised panel with a brass knob.
    for x in (1, 13):
        m.box(x, 0, 1, 11, 1, 6, DARK)
        m.box(x + 1, 0, 2, 9, 1, 4, OAK)
        m.box(x + 2, 0, 3, 7, 1, 2, LIGHT)
        m.box(x + (9 if x == 1 else 1), 0, 4, 1, 1, 1, BRIGHT)
    m.box(0, 0, 7, 25, 6, 1, LIGHT)                      # the shelf
    m.box(1, 0, 8, 23, 5, 9, (0, 0, 0))                  # open above it, between the sides
    # The letter cubbies: three dark holes in an oak block, a folded letter or two in each.
    m.box(1, 1, 8, 23, 4, 3, OAK)
    for i, x in enumerate((2, 9, 16)):
        m.box(x, 1, 8, 6, 3, 3, SHADOW)
        m.box(x + 1, 1, 8, 2 + i % 2, 2, 1 + (i + 1) % 2, PARCHMENT)
    m.box(1, 0, 11, 23, 5, 1, DARK)
    # The key board: a lighter field under the cornice, four hooks, four keys, four numbered tags.
    m.box(1, 4, 12, 23, 1, 5, LIGHT)
    for n, x in enumerate((3, 8, 13, 18)):
        m.box(x + 1, 3, 16, 1, 1, 1, DARK)               # the hook
        m.box(x, 3, 14, 3, 1, 2, BRIGHT)                 # the key's bow
        m.box(x + 1, 3, 14, 1, 1, 1, BRASS)
        m.box(x + 1, 3, 12, 1, 1, 2, BRASS)              # its shank
        m.box(x + 2, 3, 12, 1, 1, 1, BRASS)              # its bit
        m.box(x + 3, 3, 13, 1, 1, 2, PARCHMENT)          # the room's tag beside it
        m.box(x + 3, 3, 13 + n % 2, 1, 1, 1, INK)
    m.box(0, 0, 18, 25, 6, 1, LIP)                       # the cornice
    m.box(0, 0, 17, 25, 1, 1, DARK)
    return m


def guild_desk():
    m = Cub(21, 8, 15)

    def shield(m, w):
        c = w // 2
        m.box(c - 1, 0, 3, 3, 1, 4, BRIGHT)
        m.box(c, 0, 2, 1, 1, 1, BRIGHT)
        m.box(c, 0, 4, 1, 1, 2, GUILD)

    carcass(m, 21, GUILD, GUILD_LIGHT, shield)
    # The roll open on the top, a stack of papers and the clerk's quill.
    ledger(m, 3, 2, 9, 5)
    m.box(14, 2, 9, 4, 4, 2, PARCHMENT)
    m.box(14, 2, 10, 4, 1, 1, FOLD)
    m.box(15, 3, 11, 3, 3, 1, (236, 222, 180))
    quill(m, 18, 5)
    return m


def generate(output):
    output.mkdir(parents=True, exist_ok=True)
    for name, model in (("inn-reception-desk", reception_desk()), ("inn-key-cabinet", key_cabinet()),
                        ("guild-front-desk", guild_desk())):
        model.save(output, name, PREFIX)


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--out", type=Path, default=runtime_path("zz-nova-fieldcraft") / "models")
    generate(parser.parse_args().out)
