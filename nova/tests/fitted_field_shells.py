"""Check the visible top and the embedded roots of each single-volume native creature."""
import argparse
import math
from pathlib import Path
import re
import sqlite3
import sys

ROOT = Path(__file__).resolve().parents[1]
sys.path.insert(0, str(ROOT / "tools"))
from archival_art_comparison import read_alpha, unpack

# These are the single occupied joints returned by the linked Alpha fillAppearance census.
BODIES = {
    7: ("squid-body", False), 9: ("rockling-head", True),
    11: ("firebeetle-head", True), 17: ("squid-body", False),
    27: ("squid-body", False), 35: ("barkbeetle-head", True),
    37: ("squid-body", False), 50: ("porcupine-body", False),
    55: ("snoutbeetle-head", True), 57: ("slime-blue", False),
    59: ("frightener-head", True), 77: ("bunny-body", False),
    81: ("lemonbeetle-head", True), 87: ("squid-body", False),
    89: ("sand-horror-head", True), 90: ("porcupine-body", False),
    99: ("rockling-head", True),
}


def exposure(original, study, on_head, lift):
    (width, depth, height), body = original
    (xs, ys, zs), shell = study
    fore, breadth, length, high = (-.19, .91, .65, .52) if on_head else (.22, .85, .58, .54)
    roof = {}
    for x, y, z in body:
        roof[x, y] = max(roof.get((x, y), 0), z + 1)
    seen = {}
    outside = 0
    for x, y, z in shell:
        i = math.floor((.5 + ((x + .5) / xs - .5) * breadth) * width)
        j = math.floor((.5 + fore + ((y + .5) / ys - .5) * length) * depth)
        level = (.5 + lift + ((z + .5) / zs - .5) * high) * height
        outside += (i, j, math.floor(level)) not in body
        seen[i, j] = max(seen.get((i, j), -1), level)
    exposed_columns = sum(apex > roof.get(cell, 0) + .04 for cell, apex in seen.items())
    return outside, len(shell), exposed_columns, len(seen)


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    for flag in ("composed", "mods", "installed"):
        parser.add_argument("--" + flag, type=Path, required=True)
    args = parser.parse_args()
    mounts = (args.composed / "include/cube/FieldAnatomy.h").read_text(encoding="utf8")
    lifts = {int(i): float(v) for i, v in re.findall(r"case (\d+): return (0\.\d+)f;", mounts)}
    assert "NOVA_FITTED_FIELD_SHELLS" in mounts
    catalogue = (args.composed / "include/cube/FieldcraftCatalog.h").read_text(encoding="utf8")
    species = re.findall(r'\{"([^"]+)","([^"]+\.cub)",Race', catalogue)
    assert len(species) == 100 and lifts.keys() <= BODIES.keys()
    db = sqlite3.connect((args.installed / "data1.db").resolve().as_uri() + "?mode=ro", uri=True)
    try:
        for index, (original, on_head) in BODIES.items():
            name, filename = species[index]
            alpha = unpack(read_alpha(db, original))
            field = unpack((args.mods / "zz-nova-fieldcraft/models" / filename).read_bytes())
            outside, cells, top, columns = exposure(alpha, field, on_head, lifts.get(index, .43))
            assert cells * .54 <= outside < cells and top >= columns * .67, (name, outside, cells, top, columns)
            print(f"{name}: {outside}/{cells} voxel centers outside native body, {top}/{columns} columns above it.")
    finally:
        db.close()


if __name__ == "__main__":
    main()
