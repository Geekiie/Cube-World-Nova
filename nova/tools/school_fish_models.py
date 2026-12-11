"""Build the seven native voxel fish, their articulated flukes, and their landed forms."""
import argparse
import math
from pathlib import Path

from asset_paths import runtime_path
from grove_models import Cub


# The snout faces +Y. Tails hinge at the rear plane of the centred body.
PREFIX = "zzzzzzzzzz-angling-"
# Body length, nose radius, maximum girth, body height, tail length.
SHAPES = {
    "storm": (19, 2, 4, 4, 8), "koi": (16, 2, 4, 4, 7),
    "abyss": (19, 3, 4, 3, 7), "sky": (15, 1, 3, 3, 7),
    "leviathan": (26, 2, 5, 5, 10), "perch": (15, 2, 3, 4, 6),
    "char": (20, 2, 3, 3, 8),
}
# Dorsum, flank, belly, fin, markings, catchlight.
PALETTES = {
    "storm": ("30476b","5b7e9e","b5ced0","476a96","ddbb64","e6df9e"),
    "koi": ("bc8043","e4c99e","f3deaf","cb9453","c75c3b","ffdc82"),
    "abyss": ("283f53","365c66","607b79","355565","75c7bb","b4eee0"),
    "sky": ("719d9c","a2c7ba","d3dfc7","90bcbd","e3c271","eff5c2"),
    "leviathan": ("284c5d","427484","829e97","335967","a4c6bc","efc66e"),
    "perch": ("4f6b58","91a792","c4c6a3","a67f4e","5f7e66","dfc98c"),
    "char": ("374d54","596d71","c49a78","967353","cda07e","e6cc96"),
}


def paint(kind):
    length, nose, girth, height, tail_len = SHAPES[kind]
    dark, flank, belly, fin, markings, light = [tuple(bytes.fromhex(c)) for c in PALETTES[kind]]
    width = 23 if kind == "sky" else 17
    mid, level = width // 2, 7
    body = Cub(width, length, 16)
    radii = []
    for y in range(length):
        fraction = y / (length - 1)
        # Narrow wrist at the tail, full shoulder, then a stepped muzzle.
        profile = max(.22, math.sin(math.pi * fraction ** 1.24) ** .60)
        radius = round(1 + (girth - 1) * profile)
        if y >= length - 3:
            radius = max(nose, radius)
        peak = round(1 + (height - 1) * profile)
        radii.append((radius, peak))
        for z in range(-peak, peak + 1):
            half = max(1, radius - (1 if abs(z) >= peak else 0) - (1 if abs(z) >= peak and radius > 3 else 0))
            pigment = dark if z >= peak - 1 else belly if z <= -peak + 1 else flank
            for x in range(-half, half + 1):
                # Species have distinct flank markings and silhouette as well as hue.
                if kind == "koi": marked = ((y + (3 if x < 0 else 0)) % 10 in (2,3,4) and z >= -1) or (y > length-5 and z >= 2)
                elif kind == "perch": marked = y % 4 == 1 and z >= -1 and y < length-3
                elif kind == "storm": marked = (y+z//2) % 8 in (2,3) and z >= -1
                elif kind == "abyss": marked = y % 4 == 1 and z == -1
                elif kind == "char": marked = y % 5 in (1,2) and z == (y//3)%3-1
                elif kind == "leviathan": marked = y % 7 in (2,3) and z >= 1
                else: marked = y % 6 in (1,2) and z == 1
                body.box(mid+x,y,level+z,1,1,1,markings if marked else pigment)
    for side in (-1,1):
        eye_y = length-4
        eye_x = mid+side*radii[eye_y][0]
        body.box(eye_x,eye_y,level,1,2,2,(42,48,45))
        body.box(eye_x,eye_y+1,level+1,1,1,1,light)
        # Pectorals swept behind the shoulder. Sky fish glide on long, forked fins.
        span = 8 if kind == "sky" else 3 if kind == "leviathan" else 2
        for n in range(span):
            x = mid+side*(radii[length//2][0]+n)
            y = length//2-1-n//2
            body.box(x,y,level-1+n//4,1,3 if n < span-1 else 2,1,fin if n < span-1 else markings)
    for y in range(length//3,2*length//3):
        dorsal = min(3,1+(y-length//3)//2)
        if kind in ("koi","char","sky"): dorsal = 1
        body.box(mid,y,level+radii[y][1],1,1,dorsal,fin)
    if kind == "abyss":
        # A short angler filament and a luminous bead projecting over the brow.
        body.box(mid,length-5,level+3,1,1,4,dark)
        body.box(mid,length-5,level+6,1,4,1,dark)
        body.box(mid,length-2,level+5,1,2,2,light)
    if kind == "koi":
        for x in (mid-2,mid+2):
            body.box(x,length-1,level-2,1,1,2,markings)
    if kind == "perch":
        # Two dorsal fans, the first one barbed. The living fin matches the
        # markings on the same fish's cold, hand-sized catch.
        for y,h in ((3,2),(4,3),(5,2),(7,4),(8,2),(9,3),(10,1)):
            body.box(mid,y,level+radii[y][1],1,1,h,fin if h<3 else dark)
    elif kind == "storm":
        for y in (5,8,11):
            body.box(mid,y,level+radii[y][1],1,2,3,markings)
            body.box(mid,y-1,level+radii[y][1]+2,1,1,1,dark)
    elif kind == "abyss":
        for side in (-1,1):
            # Downturned jaw has two ivory teeth below the actual lure.
            body.box(mid+side*2,length-2,level-2,1,2,1,belly)
            body.box(mid+side*2,length-1,level-1,1,1,1,light)
    elif kind == "sky":
        for side in (-1,1):
            for n in range(2,8):
                body.box(mid+side*(3+n),length//2-n//2,level-1+n//4,1,1,1,light)
            body.box(mid+side*7,2,level,1,3,1,fin)
    elif kind == "leviathan":
        for y in (4,8,12,16):
            for side in (-1,1):
                body.box(mid+side*(radii[y][0]-1),y,level+2,1,3,2,markings)
            body.box(mid,y,level+radii[y][1],1,2,3,dark)
        for side in (-1,1):body.box(mid+side*2,length-2,level-1,1,1,2,belly)
    elif kind == "char":
        body.box(mid,4,level+radii[4][1],1,2,2,fin)
        for side in (-1,1):
            body.box(mid+side*3,length//2,level-2,1,3,1,light)
    else:
        for side in (-1,1):
            body.box(mid+side*3,length-3,level-2,1,3,1,belly)
            body.box(mid+side*3,length-2,level-3,1,2,1,light)
    tail = Cub(width,tail_len,16)
    for y in range(tail_len):
        flare = tail_len-1-y
        for side in (-1,1):
            lift=flare//2
            if kind in ("leviathan","storm") and side>0:lift=min(6,lift+flare//3)
            if kind=="koi":lift=max(1,flare//2)
            if kind=="sky":lift=max(0,flare//3)
            z = level+side*lift
            pigment = markings if y==0 or (kind=="char" and side<0 and y<3) else fin
            tail.box(mid-1,y,z-1,3,1,2,pigment)
            if y >= tail_len//2:
                tail.box(mid-1,y,level-1,3,1,3,flank)
            elif kind in ("koi","perch","char") and flare>1:
                # Continuous web narrows to a distinct notch at the outer rim.
                h=max(1,lift)
                base=level if side>0 else level-h
                tail.box(mid,y,base,1,1,h,fin if y%2 else flank)
            elif kind=="abyss":
                # A blunt, webbed rudder fits the ledges of a dark lake.
                h=max(1,2*lift-1)
                tail.box(mid-1,y,level-lift+1,2,1,h,flank)
                if y==1:tail.box(mid,y,level+lift,1,1,1,markings)
            elif kind=="sky":
                tail.box(mid+side*(flare//2),y,level,2,1,1,light if y<2 else fin)
    caught = Cub(width,length+tail_len,16)
    for part,offset in ((tail,0),(body,tail_len)):
        for z in range(part.h):
            for y in range(part.d):
                a = 3*part.w*(y+part.d*z)
                b = 3*caught.w*(offset+y+caught.d*z)
                caught.pixels[b:b+part.w*3] = part.pixels[a:a+part.w*3]
    return {"body":body,"tail":tail,"catch":caught}


def build(directory):
    directory.mkdir(parents=True,exist_ok=True)
    for kind in SHAPES:
        for part,model in paint(kind).items():
            model.save(directory,kind+"-"+part,prefix=PREFIX)


if __name__=="__main__":
    cli=argparse.ArgumentParser(description=__doc__)
    cli.add_argument("directory",nargs="?",type=Path,default=runtime_path("zz-nova-fieldcraft")/"models")
    build(cli.parse_args().directory)
