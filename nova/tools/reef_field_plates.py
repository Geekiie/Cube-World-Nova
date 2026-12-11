"""Ink the Chronicle's eleven reef plates from the native voxel models."""
from pathlib import Path
import json
import struct

from PIL import Image, ImageDraw

ROOT = Path(__file__).resolve().parents[1]
MODELS = ROOT / "additions/zz-nova-fieldcraft/models"
OUT = ROOT / "overrides/wollay-quests/reef_plates.lua"
RESIDENTS = [
    ("ribbon-sawfin", "Ribbon Sawfin", 150, "Its ribbon of blue narrows towards the tail. I saw it over the sloping shelf."),
    ("urchin-puffer", "Urchin Puffer", 155, "Short spines break the violet curve of its back. The whole fish fits between the coral heads."),
    ("glass-needle", "Glass Needle", 145, "From the front I nearly lost it. Side-on there was a thin line of blue-green."),
    ("amber-drake", "Amber Sea Drake", 147, "An upright amber head above a curled tail. It hangs in the water over the shelf."),
    ("reef-scuttler", "Reef Scuttler", 107, "Its red shell rides low. I had to look down between the fans to see it."),
    ("lantern-gulper", "Lantern Gulper", 152, "I could pick out the light before I could see the dark head underneath."),
    ("tide-snapper", "Tide Snapper", 25, "The broad green shell has a ridge down its back. It swims where the bottom is still in sight."),
    ("copper-razorfish", "Copper Razorfish", 154, "A copper edge catches the light along its flank. Seen from above it is almost blade-thin."),
    ("trenchjaw", "Trenchjaw", 153, "A heavy blue jaw hangs beneath the brow. The dark bottom was close behind it."),
    ("sandbar-stalker", "Sandbar Stalker", 75, "Only the long, low back showed against the sand. The snout was nearly the same color."),
    ("nerath", "Nerath Tidewake", 150, "Pale bands cross its long blue back. The whole reef seemed small when it passed."),
]


def plate(path):
    raw = path.read_bytes()
    width, length, height = struct.unpack_from("<3I", raw)
    cols = raw[12:]
    assert len(cols) == 3 * width * length * height
    voxels = {}
    for z in range(height):
        for y in range(length):
            for x in range(width):
                i = 3 * (x + width * (y + length * z))
                color = tuple(cols[i:i+3])
                if any(color):
                    voxels[x,y,z] = color

    def project(x,y,z):
        return (round(5*(y+.36*x)+3), round(5*(height-z+.23*x+.04*y)+4))

    panel = Image.new("RGB", (6*(width+length)+12, 6*(width+height+length)+12))
    brush = ImageDraw.Draw(panel)
    faces = [
        ((0,-1,0), [(0,0,0),(1,0,0),(1,0,1),(0,0,1)], .73),
        ((1,0,0), [(1,0,0),(1,1,0),(1,1,1),(1,0,1)], .87),
        ((0,0,1), [(0,0,1),(1,0,1),(1,1,1),(0,1,1)], 1.0),
    ]
    for (x,y,z),rgb in sorted(voxels.items(),key=lambda v:v[0][0]-.36*v[0][1]+.23*v[0][2]):
        for (dx,dy,dz),corners,light in faces:
            if (x+dx,y+dy,z+dz) in voxels:
                continue
            brush.polygon([project(x+i,y+j,z+k) for i,j,k in corners],
                          fill=tuple(max(1,round(c*light)) for c in rgb))
    panel = panel.crop(panel.getbbox())
    panel.thumbnail((35,23),Image.Resampling.NEAREST)
    palette = panel.quantize(9,method=Image.Quantize.MEDIANCUT)
    colors = palette.getpalette()
    letters = "abcdefghi"
    pigments = {}
    rows = []
    for y in range(panel.height):
        row = ""
        for x in range(panel.width):
            if panel.getpixel((x,y)) == (0,0,0):
                row += " "
            else:
                i = palette.getpixel((x,y))
                row += letters[i]
                pigments[letters[i]] = tuple(round((c*.85+12)/255,3) for c in colors[3*i:3*i+3])
        rows.append(row.rstrip())
    return rows,pigments


def main():
    lines = ["-- Model studies for the Chronicle. Regenerate with tools/reef_field_plates.py.", "return {"]
    for index,(model,name,race,note) in enumerate(RESIDENTS):
        rows, colors = plate(MODELS/("reef-"+model+".cub"))
        lines.append(f'    ["reef-{index}"]={{name={json.dumps(name)},race={race},')
        lines.append(f'        note={json.dumps(note)},')
        lines.append("        ink={"+",".join(map(json.dumps,rows))+"},")
        ink = ", ".join(k+"={"+",".join(map(str,v))+"}" for k,v in sorted(colors.items()))
        lines.append("        colors={"+ink+"}},")
    OUT.write_text("\n".join(lines+["}",""]),encoding="utf8")


if __name__ == "__main__":
    main()
