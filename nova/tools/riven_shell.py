"""Rebuild the chambered tide-shell relief revealed beneath the Riven Hill."""
from pathlib import Path
from grove_models import Cub


def shell(brushed):
    slab = Cub(39, 10, 25)
    # An irregular slice of ironstone. The visible face faces into the chamber.
    for x in range(39):
        top = min(23, 12 + x, 11 + (38 - x) * 2)
        for z in range(top):
            edge = x + (z // 5) * 3
            bands = ((68, 75, 77), (81, 87, 83), (116, 105, 83), (89, 87, 79))
            pigment = bands[((z + x // 9) // 3) % 4]
            depth = 5 + ((edge // 5 + z // 3) % 2)
            slab.box(x, 0, z, 1, depth, 1, pigment)

    # A chipped outer lip, successive whorls, and individual septa in the
    # exposed half. The mineral cast projects from its weathered bedding.
    silhouette = [
        "          *****      ",
        "       ***+++++***   ",
        "     **++/++++/++**  ",
        "    *+++/++++/+++++* ",
        "   *+++*******+++++* ",
        "  *+++**++++++**+++/ ",
        " *++/**++/++/++**+/  ",
        " *++*++*****+++/*+   ",
        "*++/*+*+++++*+++*    ",
        "*++*+*++**++*+++*    ",
        "*++*+*++**+*++/**    ",
        "*++*+**+++*++/**     ",
        " *+/*++***+++**      ",
        " *+++**+++/+**       ",
        "  *++/+****++        ",
        "   **++/++**         ",
        "     ******          ",
    ]
    colors = {"*": (160, 129, 87), "+": (209, 177, 119), "/": (126, 108, 79)}
    if not brushed:
        colors = {"*": (131, 118, 92), "+": (165, 149, 112), "/": (108, 102, 85)}
    for row, line in enumerate(silhouette):
        for u, mark in enumerate(line):
            if mark == " ":
                continue
            x, z = 8 + u, 21 - row
            slab.box(x, 5, z, 1, 3 if mark == "+" else 2, 1, colors[mark])
            if brushed and mark == "+" and (u + row * 2) % 9 == 0:
                slab.box(x, 8, z, 1, 1, 1, (235, 198, 133))
            if not brushed and row > 9 and (row // 2 + u // 3) % 3 == 0:
                slab.box(x, 8, z, 1, 1, 1, (123, 115, 94))
    for x, z in ((3, 5), (29, 4), (32, 6), (6, 18), (34, 13)):
        slab.box(x, 4, z, 2, 3, 1, (156, 138, 103))
        slab.box(x + 1, 5, z + 1, 2, 2, 1, (178, 158, 113))
    return slab


if __name__ == "__main__":
    models = Path(__file__).resolve().parents[1] / "additions/zz-nova-fieldcraft/models"
    for brushed in (False, True):
        shell(brushed).save(models, "tide-shell-" + ("brushed" if brushed else "buried"), prefix="zzzzzzzzzzzz-")
