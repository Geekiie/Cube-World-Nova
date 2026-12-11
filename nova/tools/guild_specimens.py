"""Carve the 24 guild bounty specimens from their field descriptions.

Models use the original CUB coordinate system with +Z up. The first and last
cell in each axis are empty so small protrusions keep their tips in previews.
"""
import argparse
import math
from pathlib import Path

from asset_paths import runtime_path
from grove_models import Cub

PREFIX = "z" * 74 + "-guild-specimen-"


def rgb(value):
    return bytes.fromhex(value)


class Carving:
    def __init__(self):
        self.voxels = {}

    def put(self, x, y, z, color):
        key = (round(x), round(y), round(z))
        if color:
            self.voxels[key] = color
        else:
            self.voxels.pop(key, None)

    def oval(self, center, radii, color):
        low = [math.floor(c - r) for c, r in zip(center, radii)]
        high = [math.ceil(c + r) for c, r in zip(center, radii)]
        for x in range(low[0], high[0] + 1):
            for y in range(low[1], high[1] + 1):
                for z in range(low[2], high[2] + 1):
                    pos = (x, y, z)
                    if sum(((p-c)/r)**2 for p,c,r in zip(pos,center,radii)) <= 1:
                        self.put(*pos,color)

    def wire(self, points, radius, color):
        for a, b in zip(points, points[1:]):
            steps = max(1, math.ceil(math.dist(a,b)*1.65))
            for i in range(steps+1):
                p = [a[j]+(b[j]-a[j])*i/steps for j in range(3)]
                if radius<=.72:
                    self.put(*p,color)
                else:
                    self.oval(p,(radius,radius,radius),color)

    def save(self, output, name):
        lo = [min(p[i] for p in self.voxels)-1 for i in range(3)]
        dims = [max(p[i] for p in self.voxels)-lo[i]+2 for i in range(3)]
        model = Cub(*dims)
        for (x,y,z),color in self.voxels.items():
            model.box(x-lo[0],y-lo[1],z-lo[2],1,1,1,rgb(color))
        model.save(output,name,PREFIX)


def greywolf_sinew(m):
    # A tendon pulled free in a long uneven loop; the loose fibers fork at the cut end.
    for n in range(3):
        points=[(10+n,5,1),(16+n,6,6),(18+n,7,13),(16+n,7,18),
                (13+n,6,20),(9+n,5,18),(5+n,5,11),(4+n,4,7),(6+n,5,4)]
        m.wire(points,1.25,("976d59","bf9275","e0b89a")[n])
    for n in range(4):
        m.wire([(5+n,5,6),(3+n,5+n%2,3),(1+n*2,4,1+n%2)],.67,"dcc1ab")
    m.wire([(16,6,10),(18,6,14),(17,6,17)],.65,"eed6bc")


def echo_membrane(m):
    # Finger bones support three spans. The scalloped trailing edge is torn between struts.
    for x in range(2,23):
        arch=round(6+11*math.sin((x-1)*math.pi/25))
        edge=round(3+4*abs(math.sin((x-2)*math.pi/7)))
        for z in range(edge,arch+1):
            y=5+(x-2)//10+(arch-z)//6
            m.put(x,y,z,("69516b","7c607b","925f79")[(x//8+z//5)%3])
    m.wire([(2,5,6),(6,6,13),(13,6,17),(19,7,15),(22,7,12)],1.2,"b49788")
    for x,z in ((8,5),(15,6),(22,5)):
        m.wire([(6,6,13),(x-2,6,9),(x,8,z)],.94,"9b807c")
    m.wire([(2,5,6),(1,4,8),(1,4,10)],1.05,"d3b99c")


def hornet_honeycomb(m):
    # Open cells carry wax rims above a thin, partly honey-filled floor.
    for i,(cx,cz,depth) in enumerate(((6,7,4),(13,7,6),(9,13,5),(16,13,4),(12,19,3))):
        for dx in range(-4,5):
            for dz in range(-4,5):
                q=max(abs(dx)*.9,abs(dz)*.86+.47*abs(dx))
                if q>3.8:continue
                if q>2.45:
                    for y in range(3,4+depth):
                        m.put(cx+dx,y,cz+dz,"edbd60" if y==3 else ("b38140" if y>4 else "dba245"))
                elif i in (0,3):
                    m.put(cx+dx,4+depth//2,cz+dz,"df8d31" if dx>0 else "efac3b")
                else:m.put(cx+dx,3+depth,cz+dz,"80603a")
    m.oval((14,8,2),(2,2,3),"dc8b32")


def meadow_gel(m):
    for center,rad,tint in (((10,9,5),(9,6,4),"5d9b61"),((6,8,8),(5,5,5),"78b16b"),
                            ((13,9,9),(6,5,6),"87c476"),((17,8,5),(4,4,3),"6aa767")):
        m.oval(center,rad,tint)
    m.oval((13,5,11),(3,1,2),"b5d88f")
    m.oval((5,5,8),(2,1,1),"c7e2a6")
    m.wire([(9,8,12),(9,7,15),(6,7,16)],.87,"658851")
    m.oval((5,7,16),(2,1,1),"a8b85b")


def springwater_gel(m):
    m.oval((11,8,4),(9,6,3),"547eaf")
    for z in range(5,21):
        t=(z-5)/16;rx=7*(1-t)+.8;ry=4.8*(1-t)+.75
        m.oval((10+4*t*t,8,z),(rx,ry,.8),"72b9cb" if z>12 else "619ebc")
    m.oval((13,7,19),(2,2,2),"9ed9d6")
    m.wire([(7,4,7),(8,4,10),(10,5,13)],1,"b7e0de")
    m.wire([(17,7,5),(20,8,7),(21,8,9)],.85,"8bc9d3")
    m.oval((4,5,3),(2,2,1),"9bd5d8")


def scriven_bone(m):
    m.wire([(4,7,4),(8,7,7),(12,8,12),(17,9,18)],2.4,"c5b394")
    for p in ((3,7,5),(5,6,2),(15,9,19),(19,9,18)):
        m.oval(p,(3,2.6,2.8),"d6c9ab")
    m.wire([(5,5,5),(8,5,8),(12,6,12),(16,7,16)],.75,"e9daba")
    for n in range(3):m.wire([(8+n*2,5+n//2,7+n*2),(10+n*2,6,7+n*2)],.62,"8e7766")
    m.oval((2,5,5),(1.5,1,1),"9a8067")


def rockling_lodestone(m):
    for x in range(-9,10):
        for y in range(-6,7):
            for z in range(-7,8):
                if abs(x)/10+abs(y)/7+abs(z)/8>1.63 or x+z>10 or x-y<-11:continue
                seam=x-z+int(y/2)
                c="9a674d" if seam in (1,2) else "bb8b66" if seam==3 else ("536674" if y+z<2 else "71818b")
                if z-y>7:c="899798"
                m.put(x,y,z,c)
    m.wire([(-6,-3,3),(-3,-5,2),(1,-5,2)],.88,"ac8d69")


def tideplate_shell(m):
    for x in range(-10,11):
        for z in range(0,16):
            t=z/15; width=1+10*math.sin(t*math.pi*.70)
            if abs(x)>width or z>15-(abs(x)/10)**2*5:continue
            ridge=abs(x)/(z+2)
            depth=2+3*math.sin(t*math.pi)-2*(abs(x)/width)**2
            hue="c59477" if int(ridge*17)%4==0 else ("b77d65" if x<0 else "d0a086")
            for y in range(2,round(depth)+3):m.put(x,y,z,hue if y==2 else "896665")
    for peak in (-9,-5,0,5,9):m.wire([(0,2,1),(round(peak*.55),1,8),(peak,2,13-abs(peak)//4)],.73,"e3bc9f")
    m.oval((0,3,1),(3,2,2),"a48776")


def vesper_veil(m):
    for x in range(21):
        edge=2+(x*5%8 if x%4<2 else 1);top=19-abs(x-10)//3
        for z in range(edge,top):
            y=5+round(1.6*math.sin(x*.64)+(top-z)*.16)
            if 4<=x<=6 and 8<=z<=11:continue
            c=("514663","625570","74647c")[round((math.sin(x*.64)+1))];m.put(x,y,z,c)
    m.wire([(0,5,17),(5,4,18),(10,5,19),(15,4,18),(20,5,16)],.96,"a48d9f")
    m.wire([(18,5,16),(19,6,12),(19,7,10)],.8,"998399")


def gnoll_braid(m):
    for j in range(3):
        points=[]
        for z in range(3,23):
            a=(z-3)*.67+j*2*math.pi/3
            points.append((8+.24*z+2.0*math.cos(a),6+1.8*math.sin(a),z))
        m.wire(points,1.48,("805c43","a77346","b68e60")[j])
    for z in (5,19):
        m.oval((8+.24*z,6,z),(3.6,2.8,1.6),"9a3931")
        m.wire([(7+.24*z,4,z),(10+.24*z,4,z)],.67,"c99868")
    for j in range(4):m.wire([(10,6,5),(8+j,5+j%2,2),(6+j*2,5+j%3,0)],.95,"926942")


def ogre_knucklestone(m):
    m.oval((11,8,7),(9,6,6),"a29077");m.oval((11,7,11),(7,4,4),"c1aa85")
    for x,z in ((4,9),(9,13),(15,13),(19,10)):m.oval((x,7,z),(3,4,3.5),"d1b793")
    for x,z in ((5,9),(10,11),(14,12),(17,9)):
        m.oval((x,3.5,z),(1.6,1.7,1.4),None)
        m.put(x,5,z,"867361")
    m.wire([(6,5,4),(10,4,4),(14,5,5)],.68,"d5bc94")


def elm_carapace(m):
    # Paired bark-beetle elytra taper together at the tail. A deep median suture
    # and warm ridges split two convex surfaces the inventory camera can read.
    for z in range(20):
        t=z/19; half=2+7*math.sin(math.pi*(.03+.86*t))**.8
        for x in range(-10,11):
            if abs(x)>half:continue
            lobe=abs(x)/(half+.15)
            arch=2+4*math.sin(math.pi*lobe)**.74*math.sin(math.pi*(.12+.73*t))
            for y in range(2,round(arch)+3):
                if not x:c="4d4030"
                elif abs(x)>=half-1:c="b19862"
                elif .47<lobe<.66:c="9f7748"
                elif y==2:c="674e36"
                else:c="87643f" if x<0 else "927147"
                if z>=17 and abs(x)<5:c="76583c"
                m.put(x,y,z,c)
    for side in (-1,1):
        for z in (5,10,15):
            m.wire([(2*side,2,z+1),(4*side,2,z),(5*side,2,z-2)],.75,"957951")
    m.oval((0,4,18),(6,3.6,3),"70573c")
    m.wire([(-5,5,19),(-3,7,20),(0,8,21),(3,7,20),(5,5,19)],.85,"ad9460")
    for x,z in ((-4,8),(-5,11),(4,13),(5,9)):
        m.put(x,8,z,"514d36")

def coalheart_wax(m):
    for cx,cy,cz,rx,ry,rz in ((10,8,4,8,6,3),(6,8,7,4,4,5),(12,9,9,5,4,6),(17,7,7,3,3,5)):
        m.oval((cx,cy,cz),(rx,ry,rz),"865344")
    for i,(x,y,z) in enumerate(((7,7,11),(12,8,14),(17,7,9))):
        m.oval((x,y,z),(3,3,2),"cf8952")
        m.oval((x,y,z+1),(1.7,1.7,1),"a96642")
        m.wire([(x,y,z+1),(x+1,y,z+3)],.8,"53443b")
        m.wire([(x-1,y-2,z),(x-2,y-3,z-2),(x-2,y-3,z-4)],.85,"e1a166")
    m.oval((18,5,3),(3,2,1.3),"b7784a")


def rain_bladder(m):
    m.oval((10,8,8),(7.4,5,7),"72968b")
    m.oval((11,8,11),(5.3,4.2,6),"86afa0")
    m.wire([(12,8,14),(14,8,17),(16,8,18),(17,8,20)],1.9,"aaab86")
    m.oval((17,8,20),(2.7,2.2,1.35),"c5b997")
    m.put(17,8,21,"726c54")
    for points in ([(5,5,9),(6,4,11),(9,4,13)],[(7,4,5),(10,3,7),(13,4,10)]):
        m.wire(points,.8,"acc7aa")
    m.wire([(14,6,5),(15,5,8),(15,6,12)],.75,"577f74")


def river_scute(m):
    for z in range(18):
        t=z/17
        half=2+7.8*math.sin(math.pi*t)**.85
        for x in range(-9,10):
            if abs(x)>half:continue
            keel=round((1-abs(x)/half)*4)
            for y in range(keel+3):
                edge=abs(x)>half-1.3
                c="9b9f6d" if edge else "4d6550" if y==0 else "70815c"
                if abs(x)<=1 and y>3:c="afb283"
                m.put(x,y,z,c)
    for z in (4,8,12):
        m.wire([(-5,0,z+1),(-2,0,z),(0,0,z-1),(3,0,z),(5,0,z+1)],.72,"738467")
        m.wire([(-5,3,z+1),(-3,5,z),(0,7,z-1),(3,5,z),(5,3,z+1)],.72,"959a69")


def grave_mycelium(m):
    m.wire([(3,7,3),(9,8,6),(15,8,10),(19,8,15)],2.45,"795b47")
    m.wire([(9,8,6),(8,8,12),(5,7,15)],1.6,"90715a")
    m.wire([(15,8,10),(19,7,9),(21,8,10)],1.4,"624e41")
    for j in range(3):
        m.wire([(5+j,5,4+j),(7+j,5,6+j),(11+j,5,7+j),(14+j,6,10+j)],.7,"d9d4ae")
    for x,z in ((4,6),(10,9),(15,12),(17,13)):
        m.wire([(x+1,6,z-1),(x,5,z+1),(x-1,4,z+2)],.72,"bac2a3")
        m.oval((x-1,4,z+2),(2,1.5,1),"d5c4aa")
    for x,z in ((5,4),(10,7),(14,9)):
        m.wire([(x,7,z),(x-1,7,z-3),(x-3,7,z-4)],.64,"b2b79c")


def rune_bearing(m):
    for y in range(12):
        outer=8.6 if y<3 or y>8 else 6.5
        for x in range(-9,10):
            for z in range(-9,10):
                r=math.hypot(x,z)
                if not 3.75<=r<=outer:continue
                c="897147" if 3<=y<=8 else "b59b63"
                if r<4.65:c="5a665b"
                if r>outer-1 and (z>0 or x<0):c="d0b778"
                m.put(x,y,z,c)
    for x,z in ((-5,4),(0,6),(5,4),(6,-2),(2,-6),(-4,-5)):
        m.wire([(x,0,z),(x+1,0,z+1),(x+1,0,z+2)],.60,"5a756b")


def phylactery_shard(m):
    for z in range(19):
        t=z/18;radius=5.7*math.sin(math.pi*(.09+.91*t))**.72
        midx=8+4*t
        for x in range(2,18):
            for y in range(1,13):
                if abs(x-midx)/1.1+abs(y-7)>radius or z>15 and x<midx and y==7:continue
                c="70587d" if x<midx else "9b80a9" if x-midx>2 else "866593"
                if y>7:c="5d526e"
                m.put(x,y,z,c)
    for z in (4,8):
        m.wire([(4,7,z),(7,4,z+1),(10,3,z+1),(14,5,z+2),(15,7,z+2)],1,"c3a06b")
    m.wire([(8,5,0),(7,4,2),(5,5,4)],1,"9f815a")
    m.wire([(13,5,12),(13,5,15),(12,6,17)],.66,"d3bad9")


def winter_fleece(m):
    for j,(x,z) in enumerate(((5,6),(8,8),(11,7),(14,9),(17,7),(19,8))):
        m.oval((x,7+j%2,z),(3.5,3,5),"c1bba4" if j%2 else "d9d1ad")
        m.wire([(x+1,6,z+1),(x,5,z-1),(x-1,6,z-4),(x-2,6,z-5)],1.2,"e6dfbf")
    m.oval((12,8,12),(6,4,4),"b8ae91")
    m.wire([(6,6,13),(10,4,14),(15,5,14),(18,7,13)],1.5,"668b95")
    m.wire([(7,5,14),(11,4,15),(14,5,15)],.75,"9ab5ac")


def crucible_heart(m):
    for x in range(-9,10):
        for y in range(-6,7):
            for z in range(-8,9):
                q=abs(x)/10+abs(y)/8+abs(z)/9
                if q>1.6 or z>6 and x>1 or z<-5 and abs(x)>4:continue
                facing=y<2 and abs(x+z//3)<4.7 and -5<=z<=6
                fissure=y>-3 and (abs(x-z-2)<1.2 or abs(x+z+3)<1.3)
                if facing or fissure:
                    c="db7745" if abs(x)>2 or y>1 else "f3aa59" if x+z>0 else "f6bd70"
                else:c="534b4a" if x-y+z<4 else "79655b"
                m.put(x,y,z,c)
    m.wire([(-4,-4,-5),(-3,-5,-1),(-5,-4,2)],1.15,"896f5d")


def rime_lens(m):
    for z in range(-9,10):
        for x in range(-8,9):
            q=(x/8)**2+(z/9)**2
            if q>1:continue
            thickness=round(1+2.8*(1-q))
            for y in range(-thickness,thickness+1):
                c="84aeba" if x+z<0 else "aeced0"
                if q>.72:c="61909e" if z<2 else "d6e4d5"
                if abs(x-1)<1.2 and abs(z)<3:c="729eac"
                m.put(x,y,z,c)
    m.wire([(-5,-2,2),(-4,-3,5),(-2,-3,6)],.88,"e7edde")
    m.wire([(3,-3,-5),(5,-2,-3)],.70,"c9ded9")


def oracle_reed(m):
    for j,(x,z) in enumerate(((6,17),(11,22),(17,15))):
        points=[(9+j,7,1),(9+j,7,7),(x,7+j%2,13),(x+(-1 if j==0 else 1),7,z)]
        m.wire(points,1.05,("8f9b6f","b6a874","8b9566")[j])
        for h in (5,11):
            xx=points[1][0] if h<8 else x
            m.wire([(xx-1,6,h),(xx+1,7,h)],.83,"c7b783")
        m.oval((x+(1 if j else -1),7,z+1),(1.5,1.3,3.1),"88734d")
    m.wire([(10,7,8),(6,6,11),(4,6,15)],1,"739372")
    m.wire([(10,7,6),(15,5,9),(18,6,12)],.9,"9ca16d")
    m.wire([(8,6,4),(10,5,4),(13,6,4)],1.05,"97664c")


def cindered_tine(m):
    m.wire([(5,7,2),(8,7,6),(11,7,10),(14,8,15),(14,8,20)],1.65,"695347")
    m.wire([(9,7,8),(7,7,11),(7,7,14)],1.12,"584c43")
    m.wire([(12,8,12),(16,8,13),(19,8,16),(20,8,18)],1.30,"795f49")
    m.wire([(13,8,16),(11,8,18),(10,8,21)],1.03,"655444")
    m.oval((5,7,2),(2.7,2.4,2),"b19573")
    for p in ((14,8,20),(7,7,14),(20,8,18),(10,8,21)):m.put(*p,"c18153")
    m.wire([(7,5,5),(10,5,9),(12,6,11)],.7,"a27751")


def lantern_silk(m):
    m.oval((10,7,11),(6,4.5,7.7),"a48c69")
    for offset in (0,2.4,4.6):
        points=[]
        for j in range(54):
            t=j/53;z=4+14*t;a=offset+2.2*math.pi*t
            width=max(.2,math.sin(math.pi*t)**.62)
            points.append((10+6*width*math.sin(a),7+4.5*width*math.cos(a),z))
        m.wire(points,1.05,("e0c68a","b5b79a","e6d99f")[round(offset/2.3)])
    m.wire([(10,7,4),(9,7,1),(11,6,-1),(14,6,0),(16,6,2),(18,6,2)],.76,"bdb48d")
    m.wire([(10,7,18),(12,7,19),(12,7,20)],.85,"e2d9b7")


SPECIMENS = (
    greywolf_sinew, echo_membrane, hornet_honeycomb, meadow_gel, springwater_gel,
    scriven_bone, rockling_lodestone, tideplate_shell, vesper_veil, gnoll_braid,
    ogre_knucklestone, elm_carapace, coalheart_wax, rain_bladder, river_scute,
    grave_mycelium, rune_bearing, phylactery_shard, winter_fleece, crucible_heart,
    rime_lens, oracle_reed, cindered_tine, lantern_silk,
)


def generate(output):
    output.mkdir(parents=True,exist_ok=True)
    for carve in SPECIMENS:
        model=Carving()
        carve(model)
        model.save(output,carve.__name__.replace("_","-"))


if __name__=="__main__":
    parser=argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--output",type=Path,default=runtime_path("zz-nova-fieldcraft")/"models")
    generate(parser.parse_args().output)

