"""Cut the Chronicle's side plates from the seven actual landed fish."""
from pathlib import Path
import json
import struct

from school_fish_models import PALETTES

KIT = Path(__file__).resolve().parents[1]
MODELS = KIT / "additions/zz-nova-fieldcraft/models"
LEAF = KIT / "overrides/wollay-quests/catch_studies.lua"
SPECIES = {82: "storm", 83: "koi", 84: "abyss", 85: "sky", 86: "leviathan",
           94: "perch", 95: "char"}


def profile(name):
    data = (MODELS / f"zzzzzzzzzz-angling-{name}-catch.cub").read_bytes()
    width, depth, height = struct.unpack_from("<3i", data)
    assert len(data) == 12 + 3 * width * depth * height
    pigments = {bytes.fromhex(rgb): ink for rgb, ink in zip(PALETTES[name], "abctde")}
    pixels = {}
    # View the fish from slightly above the flank. Long pectoral fins then
    # cross the belly, while the lure, jaws and raised dorsal spines stay clear.
    for x in range(width):
        for z in range(height):
            for y in range(depth):
                offset = 12 + 3 * (x + width * (y + depth * z))
                rgb = data[offset:offset + 3]
                if rgb in (b"\0\0\0", bytes.fromhex("ff00ff")):
                    continue
                u, v = 2 * (depth - y - 1), (height - z - 1) * 2 + (x - width // 2) // 2
                ink = pigments.get(rgb, "k" if sum(rgb) < 240 else "e")
                for dy in range(2):
                    for dx in range(2):
                        pixels[u + dx, v + dy] = ink
    left = min(x for x, _ in pixels)
    right = max(x for x, _ in pixels)
    top = min(y for _, y in pixels)
    bottom = max(y for _, y in pixels)
    return ["".join(pixels.get((x, y), " ") for x in range(left, right + 1)).rstrip()
            for y in range(top, bottom + 1)]


def main():
    lines = ["-- Side studies from the carried catch models. See tools/catch_studies.py.", "return {"]
    for species, name in SPECIES.items():
        lines.append(f"    [{species}]={{")
        lines.extend("        " + json.dumps(row) + "," for row in profile(name))
        lines.append("    },")
    LEAF.write_text("\n".join([*lines, "}", ""]), encoding="utf-8", newline="\n")


if __name__ == "__main__":
    main()
