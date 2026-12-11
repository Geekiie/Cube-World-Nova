"""Ink the traveler's costume details and meals from their actual mounted voxel art."""
import json
import math
import struct
from PIL import Image, ImageDraw
from asset_paths import runtime_path

QUESTS = runtime_path("wollay-quests")
FOOD = runtime_path("zz-nova-fieldcraft") / "models"

# The page records what the observer can see. Carrying a dish says nothing
# about the kitchen where it was made or whether the observer was the cook.
garments = (
    ("pilgrim", "Aurus's gold circlet", "zzz-attire-pilgrim-crown", "The central point stands higher than the others. Two pale braids hang below the gold band."),
    ("warden", "The Light Warden's robe", "zzz-attire-warden-robe", "Two narrow gold lines run down the pale robe. A blue-green clasp holds the cloth at the waist."),
    ("diadem", "Cyphera's imperial diadem", "zzz-attire-imperial-diadem", "A blue lens sits to one side of the iron brow. The scarf falls behind the plates."),
    ("watch", "Steel Empire field helmet", "zz-travel-helm", "I drew the rim and the shape of the visor. I could pick out the same helmet farther down the line."),
    ("preacher", "The preachers' green habit", "zzz-attire-pact-habit", "A pale chain crosses the dark folds. Its pendant hangs over the middle seam."),
    ("captain", "The skiff captain's kerchief", "zzz-attire-captain-kerchief", "The sun-faded red cloth trails behind the knot. A narrow strap holds a patch over one eye."),
    ("raider", "Coast Raider sea coat", "zzz-attire-raider-coat", "The leather strap crosses the open coat. A brass buckle stands out against the red sash."),
    ("burial", "Thesen's burial hat", "zzz-attire-burial-hat", "A low crown rises above a broad, uneven brim. I traced its edge while the old gnoll stood by the stone."),
)
meals = (
    ("skewers", "Three pieces of storm fish share a stick. Each has a browned edge and a little green between the cuts."),
    ("broth", "The lantern koi has turned the broth gold. Two pieces of fish show above the rim."),
    ("chowder", "Pale fish lies in thick cream-colored stock. A little green breaks the surface beside the larger piece."),
    ("rolls", "Each slice has a dark wrapping, a pale ring and a piece of sky fish in the middle. Both rest on a leaf."),
    ("stew", "Chunks of leviathan show through the brown stock. I drew the shape of the meat beside the rim."),
    ("perch", "The reed runs through one whole perch. The skin and narrow tail have browned over the fire."),
    ("char", "The scored orange flesh rests skin down on a board. Three darker lines cross the smoked fillet."),
)

def plate(model):
    """Paint the front, side and top faces, then reduce to a small field-book wash."""
    raw = model.read_bytes()
    width, depth, height = struct.unpack_from("<3I", raw)
    if len(raw) != 12 + 3 * width * depth * height:
        raise ValueError(model)
    voxels = {}
    for z in range(height):
        for y in range(depth):
            for x in range(width):
                i = 12 + 3 * (x + width * (y + depth * z))
                rgb = tuple(raw[i:i + 3])
                if rgb not in ((0, 0, 0), (255, 0, 255)):
                    voxels[x, y, z] = rgb

    def project(point):
        x, y, z = point
        return x - .44 * y, .18 * x + .43 * y - z

    faces = (
        ((1, 0, 0), .76, ((1, 0, 0), (1, 1, 0), (1, 1, 1), (1, 0, 1))),
        ((0, 1, 0), .95, ((0, 1, 0), (1, 1, 0), (1, 1, 1), (0, 1, 1))),
        ((0, 0, 1), 1.08, ((0, 0, 1), (1, 0, 1), (1, 1, 1), (0, 1, 1))),
    )
    polygons = []
    for x, y, z in sorted(voxels, key=lambda point: .44 * point[0] + point[1] + .51 * point[2]):
        for (dx, dy, dz), light, corners in faces:
            if (x + dx, y + dy, z + dz) in voxels:
                continue
            points = [project((x + u, y + v, z + w)) for u, v, w in corners]
            color = tuple(min(255, round(c * light)) for c in voxels[x, y, z])
            polygons.append((points, color))
    if not polygons:
        raise ValueError("Empty drawing " + model.name)
    points = [p for f, _ in polygons for p in f]
    left, right = min(x for x, _ in points), max(x for x, _ in points)
    top, bottom = min(y for _, y in points), max(y for _, y in points)
    scale = min(28 / (right - left), 19 / (bottom - top))
    cols, rows = math.ceil((right - left) * scale), math.ceil((bottom - top) * scale)
    canvas = Image.new("RGBA", (cols * 8, rows * 8))
    draw = ImageDraw.Draw(canvas)
    for face, color in polygons:
        draw.polygon([((x - left) * scale * 8, (y - top) * scale * 8) for x, y in face], fill=(*color, 255))
    small = canvas.resize((cols, rows), Image.Resampling.BOX)
    pixels = {(x, y): small.getpixel((x, y))[:3] for y in range(rows) for x in range(cols)
              if small.getpixel((x, y))[3] >= 96}
    # Plant green, tarnished blue, gold, iron, clay, linen and walnut reappear
    # across the actual costumes and kitchenware. Keep the pen line on shadow edges.
    def pigment(x, y):
        if (x, y) not in pixels:
            return " "
        r, g, b = pixels[x, y]
        if ((x - 1, y) not in pixels or (x, y + 1) not in pixels) and max(r, g, b) < 172:
            return "#"
        if max(r, g, b) < 60:
            return "#"
        if r > g * 1.37 and g < 144:
            return "2" if r > 138 and b < r * .54 else "7"
        if g > r * 1.12 and g > b * 1.08:
            return "3"
        if b > r * 1.08 or (g > r * 1.1 and b > r * 1.05):
            return "4"
        if r > b * 1.45 and g > b * 1.28 and r > 125:
            return "1"
        if min(r, g, b) > 155:
            return "5"
        if max(r, g, b) - min(r, g, b) < 32:
            return "6" if (r + g + b) // 3 > 102 else "."
        return "7" if (r + g + b) // 3 < 125 else "5"
    return ["".join(pigment(x, y) for x in range(cols)).rstrip() for y in range(rows)]

def generate():
    rows = [("attire-" + key, title, text, QUESTS / "models" / (model + ".cub"))
            for key, title, model, text in garments]
    rows += [("dish-fish-" + str(i), "", text, FOOD / ("zzzz-fish-" + model + ".cub"))
             for i, (model, text) in enumerate(meals)]
    mantle, = FOOD.glob("*-dipper-reed-mantle.cub")
    rows.append(("attire-reedwake", "Reedwake shoulder mantle",
                 "The mantle lies across the shoulder. I marked how the narrow reeds overlap at its edge.", mantle))
    parts = ["-- Ink drawings of the garb and food carried by the native actors and items.", "return {"]
    for key, title, text, model in rows:
        ink = ", ".join(json.dumps(line) for line in plate(model))
        parts.append('    [' + json.dumps(key) + ']={name=' + json.dumps(title) + ',')
        parts.append('        note=' + json.dumps(text) + ',')
        parts.append('        ink={' + ink + '}},')
    return "\n".join([*parts, "}", ""])

if __name__ == "__main__":
    (QUESTS / "traveler_studies.lua").write_text(generate(), encoding="utf-8", newline="\n")
