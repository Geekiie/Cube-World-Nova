"""Carve the cloud garden's flight feather and the fire opal from the high altar."""

import argparse
from pathlib import Path

from asset_paths import runtime_path
from grove_models import Cub


PREFIX = "z" * 72 + "-island-"


def sun_opal():
    model = Cub(20, 15, 15)
    host = ((89, 85, 98), (123, 117, 126), (155, 147, 143))
    facets = ((179, 74, 48), (227, 115, 64), (251, 167, 81), (255, 199, 119))
    for z in range(1, 14):
        for y in range(1, 14):
            for x in range(1, 19):
                dx, dy, dz = x - 9, y - 7, z - 6
                shell = (abs(dx) / 10 + abs(dy) / 8 + abs(dz) / 9)
                if shell > 1.73 or dx * dx / 91 + dy * dy / 54 + dz * dz / 66 > 1.07:
                    continue
                # Leave the rough volcanic host around the foot and the far edge.
                if z < 3 + (2 * x + y) // 10 or (y > 9 and x < 7 and z < 9):
                    color = host[(x // 4 + y // 3 + z // 2) % len(host)]
                else:
                    band = (x + 2 * z - y // 2) % 17
                    if 4 <= band <= 5 and 7 <= x + z <= 24:
                        color = (111, 205, 178)
                    elif band == 12 and y > 6 and 10 <= x + z <= 22:
                        color = (145, 151, 209)
                    elif band == 6 and z > 6:
                        color = (244, 223, 158)
                    else:
                        face = (dx + 2 * dy > 0) + (dz - dy > 3) + (2 * dz + dx > 7)
                        color = facets[face]
                model.box(x, y, z, 1, 1, 1, color)
    return model


def wind_plume():
    model = Cub(21, 10, 27)
    # The vanes bend around the shaft. Several deep notches break the outer edge.
    half_widths = (0, 0, 0, 1, 2, 2, 3, 4, 4, 5, 5, 6, 6,
                   6, 6, 5, 5, 5, 4, 4, 3, 3, 2, 1, 1)
    for z, left in enumerate(half_widths, 1):
        shaft = 5 + (z * z + 15 * z) // 85
        right = max(0, left - (1 if z >= 8 else 0))
        depth = 3 + z // 11
        for side, width in ((-1, left), (1, right)):
            for span in range(1, width + 1):
                if z in ((9, 16) if side < 0 else (12, 20)) and span >= width - 1:
                    continue
                edge = span == width
                ridge = (z - span) % 5
                color = (79, 132, 150) if edge else (111, 168, 179)
                if ridge == 0 or z > 18:
                    color = (156, 206, 202) if edge else (199, 225, 208)
                if z > 21:
                    color = (223, 219, 166)
                model.box(shaft + side * span, depth + span // 3, z, 1, 2, 1, color)
        model.box(shaft, depth, z, 1, 2, 1,
                  (148, 105, 68) if z < 5 else (214, 175, 107))
        model.box(shaft, depth - 1, z, 1, 1, 1, (233, 206, 150))
    return model


def generate(output):
    output.mkdir(exist_ok=True, parents=True)
    sun_opal().save(output, "sun-opal", PREFIX)
    wind_plume().save(output, "wind-plume", PREFIX)


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--output", type=Path, default=runtime_path("zz-nova-fieldcraft") / "models")
    generate(parser.parse_args().output)
