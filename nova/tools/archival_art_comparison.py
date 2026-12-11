"""Read local Alpha and Nova CUBs at a shared light, voxel pitch and camera angle."""
import argparse
from functools import lru_cache
import json
import math
from pathlib import Path
import sqlite3
import struct

from PIL import Image, ImageDraw, ImageFont
from sleeping_hill_models import OFFSETS


def read_alpha(db, name):
    row=db.execute("select value from blobs where key=?",(name+".cub",)).fetchone()
    if row is None:
        raise ValueError("Missing Alpha joint "+name)
    data=bytearray(row[0])
    for i in reversed(range(len(data))):
        j=(i+OFFSETS[i%len(OFFSETS)])%len(data)
        data[i],data[j]=data[j],data[i]
    return bytes(255-v for v in data)


def unpack(data):
    w,d,h=struct.unpack_from("<3i",data)
    assert len(data)==12+3*w*d*h
    vox={}
    for i,rgb in enumerate(struct.iter_unpack("3B",data[12:])):
        if any(rgb):
            vox[(i%w,i//w%d,i//(w*d))]=rgb
    return (w,d,h),vox


def joint(names,x=0,y=0,z=0,scale=1):
    return names,(x,y,z),scale


def pairs(name,x,y,z,k):
    return [joint(name,-x,y,z,k),joint(name,x,y,z,k)]


def golem(root):
    return [joint(root+"body",0,0,-5),joint(root+"head",0,4,3,.6),
            *pairs(root+"arm",5.2,-1.25,6,.9),*pairs(root+"hand",8,3,0,1),
            *pairs(root+"foot",3,1,-10.5,.755)]


def grove(refit):
    return [joint("q:zz-grove-trunk",0,0,-3.8 if refit else -5),joint("q:zz-grove-crown",0,2.75 if refit else 1,9.75 if refit else 5,.88),
            *pairs("q:zz-grove-bough",5.2,-1.25,6,.9),*pairs("q:zz-grove-knot",10.25 if refit else 8,2 if refit else 3,-.5 if refit else 0,1.03),
            *pairs("q:zz-grove-root",3.8 if refit else 3,1,-10.5,.755)]


def walker():
    return [joint("q:zz-travel-chassis"),joint("q:zz-travel-cab",0,5,9.1,.82),
            *pairs("q:zz-travel-armour",5.2,-1.25,6,1.07),*pairs("q:zz-travel-gauntlet",9.15,3,0,.87),
            *pairs("q:zz-travel-tread",3,1,-10.5,.83)]


def hood(native):
    body,head,arm=("a:lich-body","a:lich-head","a:lich-arm") if native else ("q:zz-travel-shroud","q:zz-travel-hood","q:zz-travel-sleeve")
    return [joint(body,0,0,3,1 if native else .86),joint(head,0,1,11 if native else 10,.4 if native else .65),
            *pairs(arm,4,-.7,12,1 if native else .72),*pairs("a:lich-hand",6,5,6,.75 if native else .7)]


def floating_skull():
    return [joint("q:zz-travel-hood",0,0,2.65,.62),joint("q:zz-travel-shroud",0,.35,-4.1,.62),
            joint("q:zz-travel-sleeve",0,-4.35,-2.35,.63)]


def render(fetch,parts,angle,pitch=12):
    theta,el=math.radians(angle),math.radians(pitch);s,c=math.sin(theta),math.cos(theta)
    se,ce=math.sin(el),math.cos(el)
    def project(p):
        x,y,z=p
        return x*c-y*s,-z*ce+(x*s+y*c)*se,(x*s+y*c)*ce+z*se
    faces=[]
    for name,offset,k in parts:
        (w,d,h),vox=fetch(name)
        for (x,y,z),rgb in vox.items():
            for (dx,dy,dz),corners,shade in (
                ((1,0,0),((1,0,0),(1,1,0),(1,1,1),(1,0,1)),.70),
                ((-1,0,0),((0,0,0),(0,0,1),(0,1,1),(0,1,0)),.82),
                ((0,1,0),((0,1,0),(0,1,1),(1,1,1),(1,1,0)),.91),
                ((0,-1,0),((0,0,0),(1,0,0),(1,0,1),(0,0,1)),.75),
                ((0,0,1),((0,0,1),(1,0,1),(1,1,1),(0,1,1)),1.0)):
                if dx*s*ce+dy*c*ce+dz*se<.001 or (x+dx,y+dy,z+dz) in vox:continue
                poly=[project((offset[0]+(x+u-w/2)*k,offset[1]+(y+v-d/2)*k,offset[2]+(z+t-h/2)*k))for u,v,t in corners]
                faces.append((sum(v[2]for v in poly)/4,poly,tuple(round(q*shade)for q in rgb)))
    return sorted(faces,key=lambda f:f[0])


def write_sheet(title,rows,dest,fetch):
    W=1060;step=226
    sheet=Image.new("RGB",(W,81+step*len(rows)),(239,235,221));pen=ImageDraw.Draw(sheet)
    def font(size):
        try:return ImageFont.truetype("C:/Windows/Fonts/segoeui.ttf",size)
        except OSError:return ImageFont.load_default(size=size)
    pen.text((22,12),title,font=font(24),fill=(45,55,49))
    pen.text((22,49),"Neutral joint study · daylight from above left · equal voxel pitch within each row · original colors",font=font(15),fill=(65,74,67))
    for ri,(label,parts,variant,zoom) in enumerate(rows):
        y0=81+ri*step
        pen.rectangle((0,y0,W,y0+step-2),fill=(36,45,45))
        pen.text((18,y0+6),label,font=font(18),fill=(230,226,210))
        for j,ang in enumerate((8,93,185)):
            geo=render(lambda n:fetch(n,variant),parts,ang)
            px=[x for _,poly,_ in geo for x,_,_ in poly];py=[y for _,poly,_ in geo for _,y,_ in poly]
            ox=(j+.5)*W/3-(min(px)+max(px))*.5*zoom;oy=y0+119-(min(py)+max(py))*.5*zoom
            for _,poly,rgb in geo:
                pen.polygon([(round(ox+x*zoom),round(oy+y*zoom))for x,y,_ in poly],fill=rgb)
            pen.text((j*W/3+16,y0+step-26),("Front 8°","Right 93°","Back 185°")[j],font=font(14),fill=(162,174,165))
    sheet.save(dest)


def main():
    p=argparse.ArgumentParser(description=__doc__)
    for name in ("game","before","after","output"):p.add_argument("--"+name,type=Path,required=True)
    args=p.parse_args();args.output.mkdir(exist_ok=True,parents=True)
    db=sqlite3.connect((args.game/"data1.db").resolve().as_uri()+"?mode=ro",uri=True)
    metrics={}
    @lru_cache(None)
    def fetch(name,revision):
        owner,model=name.split(":",1)
        data=read_alpha(db,model) if owner=="a" else ((args.before if revision=="old" else args.after)/"models"/(model+".cub")).read_bytes()
        dims,v=unpack(data);metrics[(revision+"/" if owner!="a" else "Alpha/")+model]={"canvas_xyz":dims,"occupied_voxels":len(v),"palette_colors":len(set(v.values()))}
        return dims,v
    write_sheet("The grove, the rider and the Steel Walker",[
        ("Alpha · Golem",golem("a:golem-"),"stock",4),
        ("R47 · Grove treant",grove(False),"old",4),
        ("Refitted treant · separate bent boughs and raised saddle",grove(True),"new",4),
        ("Steel Walker · cab, shoulder plates, fists and treads",walker(),"new",4)],args.output/"golem-treant-walker.png",fetch)
    write_sheet("Faces, cloth and working equipment",[
        ("Alpha · Lich",hood(True),"stock",4),
        ("R47 · Fortress Wraith",hood(False),"old",4),
        ("Fortress Wraith · pale skull, lower mandible and trailing teeth",floating_skull(),"new",4),
        ("Kendu · Alpha dwarf face beneath the separate fitted cap and beard",[joint("a:dwarf-head-m01"),joint("q:zz-grove-cap")],"new",6),
        ("Imperial infantry · Alpha face inside the open helmet",[joint("a:human-head-m01"),joint("q:zz-travel-helm")],"new",6),
        ("Troop parachute · vent, eight lines and two shoulder risers",[joint("q:parachute")],"new",4.7)],args.output/"hoods-uniform-and-parachute.png",fetch)
    write_sheet("The inscription and its two faces",[
        ("Sealed gate · full frame and individual dark glyphs",[joint("q:zz-grove-sealed")],"new",3.3),
        ("Awakened gate · same frame, cyan runes and blue centre",[joint("q:zz-grove-awake")],"new",3.3),
        ("Split basalt rune",[joint("q:runestone")],"new",6)],args.output/"grove-masonry.png",fetch)
    write_sheet("Companions on the original joint grids",[
        ("Alpha collie · original head",[joint("a:collie-head")],"new",6),
        ("Alpha terrier · original head",[joint("a:scottish-terrier-head")],"new",6),
        ("Alpha slime · original green body",[joint("a:slime-green")],"new",8),
        ("Volcanic, Storm and Celestial · worn crests",[
            joint("q:zz-travel-coal",-15,0,0),joint("q:zz-travel-storm"),joint("q:zz-travel-star",15,0,0)],"new",5)],args.output/"native-companion-joints.png",fetch)
    (args.output/"measured-voxel-parts.json").write_text(json.dumps(metrics,indent=2)+"\n")
    db.close()

if __name__=="__main__": main()
