"""Ink field-guide detail drawings from the shipped fieldcraft voxel models."""
import csv
import json
from pathlib import Path
from asset_paths import runtime_path
import struct


ROOT = Path(__file__).resolve().parents[1]
MODELS = runtime_path("zz-nova-fieldcraft") / "models"


def plate(model):
    data = model.read_bytes()
    width, depth, height = struct.unpack_from("<3I", data)
    if len(data) != 12 + width * depth * height * 3:
        raise ValueError(str(model))
    visible = {}
    for z in range(height):
        for y in range(depth):
            for x in range(width):
                at = 12 + 3 * (x + width * (y + depth * z))
                r, g, b = data[at:at + 3]
                if (r, g, b) in ((255, 0, 255), (0, 0, 0)):
                    continue
                u, v = x + y * .48, -z + y * .27 - x * .13
                facing = y - x * .09 + z * .06
                point = round(u * 2), round(v * 2)
                if point not in visible or visible[point][0] > facing:
                    visible[point] = facing, .30 * r + .57 * g + .13 * b
    if not visible:
        raise ValueError("Empty plate " + model.name)
    xmin, xmax = min(x for x, y in visible), max(x for x, y in visible)
    ymin, ymax = min(y for x, y in visible), max(y for x, y in visible)
    step = max(1, (xmax - xmin + 1) / 22, (ymax - ymin + 1) / 13)
    cells = {}
    for (x, y), (_, value) in visible.items():
        cells.setdefault((int((x - xmin) / step), int((y - ymin) / step)), []).append(value)
    threshold = sum(sum(a) for a in cells.values()) / sum(len(a) for a in cells.values())
    lines = []
    for y in range(max(y for x, y in cells) + 1):
        line = ""
        for x in range(max(x for x, y in cells) + 1):
            values = cells.get((x, y))
            edge = any(neighbor not in cells for neighbor in ((x-1,y),(x+1,y),(x,y-1),(x,y+1)))
            line += " " if not values else "#" if edge or sum(values)/len(values) < threshold*.85 else "."
        lines.append(line.rstrip())
    return lines


def literal(text):
    return json.dumps(text, ensure_ascii=False)


def entries(filename):
    with (ROOT / "verification" / filename).open(encoding="utf-8-sig", newline="") as file:
        return list(csv.DictReader(file))


def generate():
    output = ["-- Field drawings made from the same voxel art as the observed specimens.",
              "return {", "species={"]
    for row in entries("fieldcraft-catalog.csv"):
        art = ",".join(map(literal, plate(MODELS / row["Encounter model"])))
        output.append(f'[{int(row["Index"])}]={{ink={{{art}}},area={literal(row["Habitat"])},move={literal(row["Tactic"])} }},')
    output += ["},", "goods={"]
    for row in entries("fieldcraft-items.csv"):
        art = ",".join(map(literal, plate(MODELS / row["Model"])))
        place = row["Station"]
        text = (row["Source"].replace("; ", " and ") + " at " + place + ".") if place else row["Use"].rstrip(".") + "."
        output.append(f'[{int(row["Index"])}]={{ink={{{art}}},use={literal(text)} }},')
    output += ["}", "}"]
    return "\n".join(output) + "\n"


if __name__ == "__main__":
    (runtime_path("wollay-quests") / "field_plates.lua").write_text(generate(), encoding="utf-8", newline="\n")
