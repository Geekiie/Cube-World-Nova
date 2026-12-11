"""Compare authored CUB/WAV bytes and optionally render an orthographic asset review."""
import argparse
import hashlib
from pathlib import Path
import struct
import sys
import tempfile
import wave

HERE=Path(__file__).resolve().parents[1]
sys.dont_write_bytecode=True
sys.path.insert(0,str(HERE/'tools'))
from travel_models import generate
from quest_attire import generate as generate_attire
from moonwake_models import generate as generate_whale

def voxels(p):
    raw=p.read_bytes()
    w,d,h=struct.unpack_from('<iii',raw)
    assert len(raw)==12+3*w*d*h
    values={}
    for i in range(w*d*h):
        at=12+3*i
        c=tuple(raw[at:at+3])
        if any(c):values[(i%w,i//w%d,i//(w*d))]=c
    return (w,d,h),values


def check_new_models(source, out):
    expected_attire = {"pilgrim-crown", "warden-hair", "warden-robe", "imperial-diadem", "imperial-plate",
                       "pact-cowl", "pact-habit", "raider-kerchief", "captain-kerchief", "raider-coat", "burial-hat"}
    generate_attire(out)
    generate_whale(out)
    names = {"zzz-attire-"+n+".cub" for n in expected_attire}
    names.update("zzz-moonwake-"+n+".cub" for n in ("body", "flukes", "port", "starboard"))
    shipped = {p.name for prefix in ("zzz-attire-", "zzz-moonwake-") for p in source.glob(prefix+"*.cub")}
    assert {p.name for p in out.glob("*.cub")} == names == shipped
    for name in names:
        assert (out/name).read_bytes() == (source/name).read_bytes(), name

    # Check the central Alpha face plane at eye level. Each shell leaves both
    # eyes exposed apart from the captain's patch and the empress's monocle.
    for name, front, level, eyes in (("pilgrim-crown",11,6,(6,11)), ("warden-hair",11,8,(6,11)),
                                     ("imperial-diadem",11,7,(6,)), ("pact-cowl",15,8,(6,11)),
                                     ("raider-kerchief",14,7,(5,12)), ("captain-kerchief",14,7,(12,))):
        _, vox = voxels(out/("zzz-attire-"+name+".cub"))
        assert all(not (x in eyes and y >= front and z == level) for x,y,z in vox), name
    _, port = voxels(out/"zzz-moonwake-port.cub")
    dims, starboard = voxels(out/"zzz-moonwake-starboard.cub")
    assert {(dims[0]-1-x,y,z):color for (x,y,z),color in starboard.items()} == port
    _, flukes = voxels(out/"zzz-moonwake-flukes.cub")
    assert (0,4,2) in flukes and (25,4,2) in flukes and (12,1,2) not in flukes
    _, whale = voxels(out/"zzz-moonwake-body.cub")
    assert sum(1 for x,y,z in whale if y == 2) < sum(1 for x,y,z in whale if y == 27)

def report(parts,statics):
    from PIL import Image,ImageDraw
    rows=[
        ('Steel Walker',[('cab',0,0,34),('chassis',0,0,18),('armour',-13,0,26),('armour',13,0,26),
                         ('gauntlet',-13,1,17),('gauntlet',13,1,17),('tread',-4,0,4),('tread',4,0,4)]),
        ('Fortress Wraith',[('hood',0,0,20),('shroud',0,1,6),('sleeve',0,-6,7)]),
        ('Empire uniform',[('helm',0,0,17),('coat',0,0,5)]),
        ('Slime crests',[('facet',-12,1,3),('coal',-3,0,3),('storm',7,-1,3),('star',15,-3,3)]),
        ('Pack hardware',[('belt',0,0,3),('dial',-6,0,12),('needle',6,-2,12)])]
    sheet=Image.new('RGB',(750,720),(231,227,215))
    canvas=ImageDraw.Draw(sheet); canvas.text((18,8),'CUB socket studies   /   front, right and back',fill=(45,47,45))
    for row,(name,layout) in enumerate(rows):
        y0=33+row*134
        canvas.text((15,y0+5),name,fill=(45,47,45))
        mesh={}
        for key,u,v,h in layout:
            dims,vox=parts[key]
            for (x,y,z),color in vox.items():
                px=x-dims[0]//2;py=y-dims[1]//2;pz=z-dims[2]//2
                if key=='armour' and u<0: px=-px
                if key in ('needle','dial'): py,pz=-pz,py
                mesh[(px+u,py+v,pz+h)]=color
        for i,(dx,dy) in enumerate(((0,1),(1,0),(0,-1))):
            plane={}
            for (x,y,z),color in mesh.items():
                screen=x*dy-y*dx
                at=(screen,z);depth=x*dx+y*dy
                if at not in plane or plane[at][0]<depth:plane[at]=(depth,color)
            x0=175+i*222; top=max(v for _,v in plane); low=min(v for _,v in plane)
            scale=min(4,102/max(1,top-low))
            for (x,z),(depth,colour) in plane.items():
                near=plane.get((x-1,z+1),(depth,None))[0]
                mul=.79 if near>depth+1 else 1
                rgb=tuple(round(v*mul) for v in colour)
                u=round(x0+x*scale);v=round(y0+21+(top-z)*scale)
                canvas.rectangle((u,v,round(x0+(x+1)*scale)-1,round(y0+21+(top-z+1)*scale)-1),fill=rgb)
    canvas.text((15,702),'Static projections, approximate socket placement. No game renderer, poses, lighting, or camera.',fill=(60,60,60))
    sheet.save(statics)

def main():
    p=argparse.ArgumentParser()
    p.add_argument('--sheet',type=Path)
    p.add_argument('--mods',type=Path,default=HERE/'overrides')
    args=p.parse_args()
    source=args.mods/'wollay-quests'
    with tempfile.TemporaryDirectory() as d:
        out=Path(d);generate(out)
        actual={f.relative_to(out) for f in out.rglob('*') if f.is_file()}
        expected={p.relative_to(source) for p in (source/'models').glob('zz-travel-*.cub')}
        expected.add(Path('models/parachute.cub'))
        expected.add(Path('assets/db/data2.db/travel-heart.wav'))
        assert expected==actual
        parts={}
        for key in sorted(actual):
            assert hashlib.sha256((out/key).read_bytes()).digest()==hashlib.sha256((source/key).read_bytes()).digest(),key
            if key.suffix=='.cub':
                dims,vox=voxels(out/key);assert 0<len(vox)<dims[0]*dims[1]*dims[2]
                parts[key.stem.removeprefix('zz-travel-')]=(dims,vox)
        with wave.open(str(out/'assets/db/data2.db/travel-heart.wav'),'rb') as audio:
            assert audio.getparams()[:4]==(1,2,22050,9702)
        if args.sheet:report(parts,args.sheet)
        dims, canopy = voxels(out/'models/parachute.cub')
        assert dims == (33,27,31)
        assert (12,13,0) in canopy and (20,13,0) in canopy and (16,13,0) not in canopy
        assert not any((16,13,z) in canopy for z in range(21,31))
        assert len({rgb for (x,y,z),rgb in canopy.items() if z >= 22}) >= 5
        check_new_models(source/'models', out/'fitted')
        print('Eleven costume pieces and four whale pieces reproduced. Face openings, mirrored fins and bifurcated flukes passed.')
        print(f'{len(parts)} CUBs and the 440 ms mono heartbeat reproduced byte for byte.')
        for k in ['cab','chassis','armour','gauntlet','tread','hood','shroud','sleeve','helm','coat','facet','coal','storm','star']:
            print(k,parts[k][0],len(parts[k][1]),len(set(parts[k][1].values())))
if __name__=='__main__':main()

