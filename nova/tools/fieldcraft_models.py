"""Build Nova's socketed field fauna, specimens, herbs and smith/cook patterns.

The inventory table is the source for every model filename. Native Alpha rigs
supply faces, paws and joints. Model-space +Y is forward, and Z is up.
"""
import csv
import math
import struct
from functools import lru_cache
from pathlib import Path
from asset_paths import runtime_path
from fieldcraft_anatomy import anatomy
from field_crests import mounted
from field_specimens import botanical, specimen
from field_wares import ware

ROOT = Path(__file__).resolve().parents[1]
OUT = runtime_path("zz-nova-fieldcraft") / "models"
PALETTES = [
    ((78,83,111),(106,163,178),(174,224,229)),
    ((82,73,62),(152,114,71),(226,185,115)),
    ((57,88,100),(94,152,151),(171,218,186)),
    ((76,72,53),(102,133,75),(178,193,102)),
    ((87,61,66),(160,91,74),(231,161,91)),
    ((70,65,83),(113,107,144),(185,174,198)),
    ((72,80,54),(119,138,83),(194,181,113)),
    ((78,100,117),(142,166,180),(212,226,217)),
    ((102,82,65),(169,128,77),(224,193,128)),
    ((72,73,62),(111,135,86),(182,170,125)),
]
WOOD=(109,78,56)
STEEL=(153,166,170)
LINEN=(207,190,146)
DARK=(71,57,54)

def cub(name, dims, paint, out=None):
    w,d,h=dims
    vox=bytearray(w*d*h*3)
    for z in range(h):
        for y in range(d):
            for x in range(w):
                color=paint(x-(w-1)/2,y-(d-1)/2,z)
                if color:
                    i=3*((z*d+y)*w+x)
                    vox[i:i+3]=bytes(color)
    assert sum(vox),name
    destination = OUT if out is None else out
    (destination/name).write_bytes(struct.pack("<3i",w,d,h)+vox)

def alpha_tone(color):
    """Lift a muted study colour to the clean, saturated hues of Alpha's items.

    Alpha's potions, herbs and foods use pure, bright material colours (a
    green of (13,145,0), a red of (212,0,17), bread at (242,155,53)); greys
    and whites stay neutral. Hue is kept, so every habitat stays itself.
    """
    r,g,b=(c/255 for c in color)
    hi,lo=max(r,g,b),min(r,g,b)
    if hi<=0:return tuple(color)
    s,v=(hi-lo)/hi,hi
    if s<.12:
        k=min(1.08,1/hi)
        return tuple(max(8,min(255,round(c*k))) for c in color)
    s2,v2=min(.92,s*1.45+.12),min(1,v*1.12+.04)
    # Rebuild the colour at the new saturation and value along its own hue.
    out=[]
    for c in (r,g,b):
        t=(c-lo)/(hi-lo)
        out.append(max(8,min(255,round(255*v2*(1-s2+s2*t)))))
    return tuple(out)

def alpha_cub(name, dims, paint, out, crop=True, tone=True):
    """Write a CUB the way Alpha's item models are painted.

    Alpha items are a handful of flat, saturated tones. The only shading baked
    into them is a clean step per height layer (a potion runs from a dark
    base to a lit shoulder), never a per-voxel grain. Each material colour is
    lifted with alpha_tone and stepped in bands of two layers from 0.88 at
    the foot to 1.06 at the crown. A dropped item is cropped to its own
    bounds so the inventory, which scales a model by its largest canvas side,
    shows it as large and chunky as Alpha's icons; the voxel pitch on the
    ground is unchanged. A model already painted in Alpha's own colours
    passes tone=False and keeps them.
    """
    w,d,h=dims
    grid={}
    for z in range(h):
        for y in range(d):
            for x in range(w):
                color=paint(x-(w-1)/2,y-(d-1)/2,z)
                if color:grid[x,y,z]=tuple(color)
    assert grid,name
    lo=[min(p[i] for p in grid) for i in range(3)]
    hi=[max(p[i] for p in grid) for i in range(3)]
    if crop:
        size=[hi[i]-lo[i]+1 for i in range(3)]
        # Keep at least half of the canvas open so a solid piece still has air
        # around it in the 3D slot preview.
        while size[0]*size[1]*size[2]<=2*len(grid):
            axis=min(range(3),key=lambda i:size[i])
            size[axis]+=2;lo[axis]-=1
    else:
        size=[w,d,h];lo=[0,0,0]
    bands=max(1,(hi[2]-min(p[2] for p in grid)+2)//2)
    base=min(p[2] for p in grid)
    tones={}
    vox=bytearray(size[0]*size[1]*size[2]*3)
    for (x,y,z),color in grid.items():
        band=(z-base)//2
        f=.88+.18*band/max(1,bands-1)
        lit=tones.setdefault(color,alpha_tone(color) if tone else color)
        i=3*(((z-lo[2])*size[1]+(y-lo[1]))*size[0]+(x-lo[0]))
        vox[i:i+3]=bytes(max(8,min(255,round(c*f))) for c in lit)
    (out/name).write_bytes(struct.pack("<3i",*size)+vox)

@lru_cache(maxsize=100)
def socket_study(terrain, role):
    return anatomy(terrain*10+role, PALETTES[terrain])


def frond(terrain,role,x,y,z):
    """Claws attach at the roots, plates overlap, feathers retain their shaft."""
    sculpt=socket_study(terrain,role)
    if sculpt:
        return sculpt.get((round(x),round(y),round(z)))
    dark,mid,tip=PALETTES[terrain]
    width=abs(x)
    cut=terrain%3
    lean=(terrain//3-1)*.18
    u=y-lean*z
    if role==0:
        side=abs(width-(1.2+z*.32))
        if terrain==7 and z<6 and abs(x)<1 and abs(u+2.2)<1.1:return tip
        if z<10+cut and side+abs(u-(z*.37-1))<2.8-z*.19:
            return tip if z>7 else mid if (z+int(width))%4 else dark
    if role==1:
        shell=(x/(7.6-cut*.3))**2+((u+1)/6.5)**2
        top=2.3+(1-shell)*4
        if shell<=1 and top-2.6<=z<=top+1:
            return tip if width<1.1 else dark if (int(u+8)+int(width/3))%4==0 else mid
        if width<.9 and abs(u+1)<4 and top<z<top+2+cut:return tip
    if role==2:
        if abs(u+1)<2 and abs(width-3)<2 and z<4:return dark
        for i in (-2,0,2):
            if abs(x-i*2)<=.8+max(0,3-z)*.3 and abs(u-1-z*.32)<1.6 and z<=6+(2-abs(i))*2+cut:return tip if z>5 else mid
    if role==3:
        for i in range(-2,3):
            reach=9-abs(i)+cut
            if z<=reach and abs(x-i*(1+z*.22))<1.8-z*.09 and abs(u+z*.32+abs(i)*.7)<1.15:
                return tip if z>reach-2 else mid if abs(x-i*(1+z*.22))>.5 else dark
    if role==4:
        a=width-(1+z*.38)
        if z<11 and abs(a)+abs(u-z*.13)<2.3-.09*z:return tip if z>8 else mid
        if z>=4 and z<9+cut and abs(width-(2.5+(z-4)*.95))+abs(u+1.4)<1.45:return tip
    if role==5:
        for i in (-1,1):
            if ((x-i*3)/3.4)**2+((u+1)/4)**2+((z-3)/3.3)**2<1:
                return dark if (round(x)+round(u))%4==0 else mid
            if abs(x-i*3)<1 and abs(u+1)<1.5 and z<8+cut:return tip
    if role==6:
        # A darner's split wing, a cicada's broad vane and the hooked ends of
        # a turbine blade describe different flight surfaces in silhouette.
        sweep=(.30,.82,.53,.42,.7,.36,.63,.23,.81,.46)[terrain]
        shoulder=(3,2,2.4,3.6,2.5,3.4,1.9,3,2.2,2.8)[terrain]
        rise=(.60,.37,.7,.53,.78,.45,.43,.83,.49,.56)[terrain]
        if 1<=width<=8 and abs(u+width*sweep-1)<max(.7,shoulder-width*.22) and abs(z-1-width*rise)<1.1:
            return tip if width>6 else dark if abs(u+width*.5-1)<.6 else mid
        if terrain in (2,6,9) and width>2 and abs(z-1-width*.42)<.8 and abs(u+width*.72+1.5)<1.2:return mid
    if role==7:
        if width<1.2 and abs(u+1)<1.4 and z<7:return dark
        sph=(x/(3.3+cut*.3))**2+((u+1)/3)**2+((z-7)/3.3)**2
        if sph<1:return tip if z==8 and width<2 else mid
        if abs(width-4)<1.2 and abs(u+z*.2)<1.2 and z<6+cut:return mid
    if role==8:
        for j in range(3):
            t=z-1
            if 0<=t<7+cut-j and abs(width-(2+j+t*.33))+abs(u-(4-j*3-t*.35))<1.8-t*.14:
                return tip if t>4 else mid
    if role==9:
        for i in range(6+cut):
            theta=i*2*math.pi/(6+cut)
            r=2+z*.43
            if z<7+(i%3) and abs(x-r*math.cos(theta))+abs(u-r*math.sin(theta))<2.4-.13*z:
                return tip if z>5 else mid

def generate(destination):
    destination.mkdir(parents=True,exist_ok=True)
    ledger=ROOT/"verification"/"fieldcraft-catalog.csv"
    with ledger.open(encoding="utf-8-sig",newline="") as stream:
        rows=list(csv.DictReader(stream))
    for row in rows:
        index=int(row["Index"])
        terrain,role=divmod(index,10)
        old={}
        for z in range(12):
            for y in range(-7,8):
                for x in range(-8,9):
                    pigment=frond(terrain,role,x,y,z)
                    if pigment: old[x,y,z]=pigment
        living=mounted(index,PALETTES[terrain],old)
        alpha_cub(row["Encounter model"],(17,15,12),living.paint,destination,crop=False)
        removed=specimen(index,PALETTES[terrain])
        alpha_cub(f"nf-item-{index:03}.cub",(17,15,11),removed.paint,destination)
    for terrain,palette in enumerate(PALETTES):
        plant=botanical(terrain,palette)
        alpha_cub(f"nf-item-{100+terrain:03}.cub",(13,11,13),plant.paint,destination)
    for index in range(110,260):
        if index<210:
            terrain,form=divmod(index-110,10)
        else:
            terrain,pair=divmod(index-210,5)
            form=10+pair
        piece=ware(terrain,form,PALETTES[terrain])
        alpha_cub(f"nf-item-{index:03}.cub",(17,13,18),piece.paint,destination)

if __name__=="__main__":
    generate(OUT)
