"""Build the cave models in the existing six slots per biome. No slot renumbering.

Run with the folder containing the shipped cave-growth .cub files as --output.
Unlisted slots keep their authored models. Cube units are scaled by CaveFoliage.h.
"""
import argparse
import math
from pathlib import Path
import random
import struct

# shadow, body, sun face, tip
rocks={
4:('403b39','836c5d','b6a092','ebd4c2'),
10:('564941','a89776','cebc97','eee0bd'),
13:('612d19','bc5719','ee9e29','ffe395'),
17:('463332','946044','d29749','f5ce89'),
27:('545569','afaec4','e1dbdf','fffaf1'),
34:('382347','663f97','ad74ea','ebccff'),
44:('241f2b','443541','893f2d','f38a42'),
45:('254368','5491ba','a1dbec','e1feff'),
52:('312f36','66554d','a47b55','dde0d4'),
53:('30676d','4baea8','87dacf','d7ffe3'),
72:('241936','48327d','8a68c2','dfb6fa'),
76:('222c64','3865a4','63cdea','defff9'),
77:('2c1823','5b2735','bd4332','fcba4b'),
95:('3b578d','72a3de','b3daf3','effaff'),
98:('2a2536','645578','9a859c','f7c994')}

# Low cover, understory, stone, second low cover, tall landmark, rare landmark.
# Named palettes contrast with the local rock and stay dark at ground level.
minerals = {
     4: ('moss', 'tuft fern drip caps shelf cairn'),
    10: ('sage', 'sprig bells chalk tuft cairn fern'),
    13: ('honey', 'tuft fern prism caps shelf twin'),
    17: ('rust', 'shale sprig brass tuft pipes chimney'),
    27: ('sage', 'sprig reeds salt shale bells stack'),
    34: ('jade', 'tuft caps prism sprig geode twin'),
    44: ('ash', 'shale sprig basalt tuft chimney obsidian'),
    45: ('ice', 'tuft bells ice caps cairn twin'),
    52: ('moss', 'shale caps coal tuft shelf timber'),
    53: ('sand', 'sprig bells glass shale cactus twin'),
    72: ('void', 'sprig fern glass caps bells geode'),
    76: ('dusk', 'tuft bells prism shale geode twin'),
    77: ('ember', 'shale tuft obsidian sprig basalt chimney'),
    95: ('ice', 'shale sprig ice tuft stack twin'),
    98: ('dusk', 'shale caps glass tuft cairn geode'),
}
# Replace duplicate sprout and oversized flower variants with distinct forms.
organic = {
     0: ('moss','caps shelf'), 8: ('honey','sprig fern'),
     9: ('plum','tuft shelf'), 11: ('jade','caps fern'),
    12: ('moss','caps shelf'), 18: ('jade','sprig reeds'),
    24: ('rust','tuft timber'), 25: ('dusk','tuft shelf'),
    26: ('honey','sprig bells'), 28: ('sage','caps reeds'),
    33: ('rust','caps fern'), 35: ('sage','tuft cairn'),
    47: ('jade','sprig reeds'), 49: ('plum','fern shelf'),
    64: ('jade','sprig reeds'), 65: ('plum','caps fern'),
    67: ('moss','sprig shelf'), 68: ('sand','shale cairn'),
    71: ('dusk','caps shelf'), 78: ('void','tuft cairn'),
    81: ('sage','shale stack'), 85: ('rust','caps bells'),
    87: ('void','sprig shelf'), 96: ('jade','tuft sprig'),
    99: ('moss','caps fern'),
}
# Shadow, leaf, rim, fruit, fruit tip
greens = {
 'moss':'223829 42754a 94bb4c d66035 ffc987',
 'honey':'363d26 797b31 c5bf50 a64125 ffa454',
 'sage':'2e4034 657f60 a5bf88 c0a478 ffe6ae',
 'rust':'362331 824139 c67944 c03e32 ffd064',
 'jade':'12383c 24756b 66c59c 61b7db d6f4d9',
 'plum':'382949 825077 d1788c cc61ba f7c2e1',
 'dusk':'193052 356788 74cccb 875ec6 e5adff',
 'void':'251936 514188 a374da 4282b8 96dfff',
 'ash':'291f2b 633434 a74d30 d65b22 ffad4c',
 'ember':'241e29 562830 96312b db441f f99327',
 'ice':'233c53 376c82 90bfd4 648bce dff9fe',
 'sand':'544431 92853f dcbc6c c25a38 ffc477',
}
def palette(s):
    return [bytes.fromhex(c) for c in s.split()]

wood=palette('2b1f23 533526 88563a c28950 e7b875')
rock=palette('302d38 534c53 807173 ab9580 cbb99a')
metal=palette('332c31 755039 a86a37 d89845 f6ce75')

def slots():
    for look,(hue,forms) in minerals.items():
        for k,form in enumerate(forms.split()):
            yield look,k,hue,form
    for look,(hue,forms) in organic.items():
        for k,form in zip((3,5),forms.split()):
            yield look,k,hue,form

def sculpt(look,k,hue,form):
    rng=random.Random(look*193+k*37)
    plant=palette(greens[hue])
    cut=[bytes.fromhex(c) for c in rocks[look]] if look in rocks else rock
    # Local origin at the foot. Crop after modelling, retaining the planting pivot.
    vox={}
    def dot(x,y,z,c):
        if z>=0: vox[round(x),round(y),round(z)]=c
    def line(a,b,c,w=0):
        steps=1+int(2*max(abs(i-j) for i,j in zip(a,b)))
        for t in range(steps+1):
            x,y,z=[i+(j-i)*t/steps for i,j in zip(a,b)]
            for u in range(-w,w+1):
                for v in range(-w,w+1):dot(x+u,y+v,z,c)
    def disk(x,y,z,r,col,cap=False):
        # Clipped square, bevelled corners. One continuous value per plane.
        for u in range(-r,r+1):
            for v in range(-r,r+1):
                if abs(u)+abs(v)>r+round(r*.45):continue
                face=0 if u==-r else 1 if v==r or u+v<-r else 2 if v==-r or u==r else 1
                dot(x+u,y+v,z,col[-1] if cap else col[face])
    def stone(x,y,z,r,h,p,skew=0):
        for j in range(h):
            rad=r-(1 if j==h-1 and r>=2 else 0)
            disk(x+skew*j//h,y,z+j,rad,p,j==h-1)

    def shard(x,y,z,r,h,slope=1):
        # A long straight shaft, clipped bevels, and four sloped crown faces.
        # Its axis never bends or sprouts branches. Tilt the top cut only.
        for u in range(-r,r+1):
            for v in range(-r,r+1):
                if abs(u)+abs(v)>r+r//2:continue
                m=max(abs(u),abs(v))
                bevel=max(0,(m*3+abs(u+v)//2+slope*u)//2)
                if form in ('glass','ice'):
                    bevel=(r+u) if form=='ice' else abs(v)+max(0,u)
                top=h-1-bevel
                for dz in range(top+1):
                    face=0 if u< -r*.65 else 2 if v< -r*.65 else 1
                    if abs(u)+abs(v)==r+r//2:face=2 if u>=0 else 1
                    if dz>=h-1-bevel-1:
                        face=3 if v<=-abs(u) else 2 if u<0 else 1
                    elif u==-r//2 and v==-r and h//2<dz<h-3:face=3
                    elif dz<3:face=max(0,face-1)
                    elif u==r and v==0:face=2
                    dot(x+u,y+v,z+dz,cut[face])
    def leaf(angle,h,length,width):
        dx,dy=math.cos(angle),math.sin(angle)
        prev=(0,0,0)
        for j in range(1,13):
            t=j/12
            x,y=dx*length*t,dy*length*t
            z=h*(1.32*t-.32*t*t)
            c=plant[0 if t<.26 else 1 if t<.8 else 2]
            line(prev,(x,y,z),c)
            w=round(width*math.sin(math.pi*t))
            line((x-dy*w,y+dx*w,z),(x+dy*w,y-dx*w,z),c)
            if w and j>5:dot(x-dy*w,y+dx*w,z,plant[2])
            prev=x,y,z
    def leaves(n,height,width):
        for i in range(n):
            leaf(i*2.4+rng.random()*.35,height*rng.uniform(.55,1.12),rng.uniform(4,8),width)
    if form in ('prism','twin','ice','glass','obsidian'):
        stone(0,0,0,6,3,rock)
        if form=='twin':
            shard(-3,1,1,3 if look in (34,76) else 4,24)
            shard(4,-2,1,3,12+look%7,-1)
        elif form=='ice':
            shard(0,0,1,4,19,-1)
            stone(4,-4,0,2,5,cut)
        elif form=='glass':
            shard(0,0,1,4,16,-1)
        else:
            shard(0,0,1,5,18+rng.randrange(3))
        stone(-4,-4,0,2,3,rock)
        stone(5,2,0,2,4,rock)
    elif form=='geode':
        # A split basalt shell, lined with a bright irregular ring of facets.
        for x in range(-9,10):
            for z in range(18):
                r=math.hypot(x,(z-8)*1.06)
                if r>9.4:continue
                back=round(5*math.sqrt(max(0,1-(r/9.4)**2)))
                front=round(-3+max(0,6-r)*.9)+rng.randrange(2)
                for y in range(front,back+1):
                    if y==front and r<7.6:
                        col=cut[rng.choice((1,1,2,3)) if r>4 else rng.randrange(2)]
                    else:col=rock[2 if z>12 else 1 if x>0 else 0]
                    dot(x,y,z,col)
        stone(0,0,0,6,3,rock)
        shard(-4,-4,0,2,7)
    elif form in ('salt','brass','coal','stack'):
        for x,y,r,h in [(0,1,4,14 if form=='stack' else 9),(-4,-3,2,5),(4,-2,2,6)]:
            for z in range(h):
                for u in range(-r,r+1):
                    for v in range(-r,r+1):
                        edge=abs(u)==r and abs(v)==r
                        dot(x+u,y+v,z,cut[3 if z==h-1 else 2 if edge else 1 if v<0 else 0])
    elif form in ('basalt','chimney','pipes'):
        columns=[(-4,0,3,12),(2,2,3,19),(3,-4,2,8)]
        if form=='chimney':
            columns=[(0,0,5,15),(-5,-3,2,6)]
        for x,y,r,h in columns:
            for z in range(h):
                rim=r+max(0,(h//2-z)//3) if form=='chimney' else r
                disk(x,y,z,rim,metal if form=='pipes' else cut,z==h-1)
                if form=='pipes' and z in (2,h-3):disk(x,y,z,r+1,metal)
            if form!='basalt':
                disk(x,y,h-1,r-1,rock[:2]+[rock[0]],True)
    elif form=='drip':
        for x,y,r,h in [(0,0,5,19),(5,3,2,8)]:
            for z in range(h):disk(x,y,z,round(r*(1-z/h)**1.5),cut,z==h-1)
    elif form in ('shale','chalk','cairn'):
        p=[bytes((a*3+b)//4 for a,b in zip(c,cut[1])) for c in rock] if form=='shale' else cut
        n={'cairn':5,'shale':2,'chalk':3}[form]
        z=0
        for j in range(n):
            r=(6-j) if n>2 else 4-j
            h=3 if n>2 else 2
            stone(j%2*2-1,rng.choice((-1,0,1)),z,r,h,p,1)
            z+=h
        stone(5,-3,0,2,2,rock)
    elif form in ('sprig','tuft','bells','reeds'):
        leaves(9,5 if form=='sprig' else 8,2 if form=='sprig' else 1)
        if form in ('bells','reeds'):
            for i in range(4):
                x,y=round(4*math.cos(i*2.4)),round(4*math.sin(i*2.4))
                h=rng.randrange(11,19)
                line((0,0,0),(x,y,h),plant[1])
                if form=='reeds':
                    for z in range(h-3,h+1):disk(x,y,z,1,wood,z==h)
                else:
                    line((x,y,h),(x+2,y,h+1),plant[2])
                    for z in range(h-2,h+2):
                        disk(x+3,y,z,2 if z<h else 1,plant[2:5],z==h-2)
    elif form=='fern':
        for i in range(5):
            a=i*2.4
            dx,dy=math.cos(a),math.sin(a)
            h=rng.randint(9,15)
            prev=(0,0,0)
            for j in range(1,11):
                t=j/10
                x,y=dx*t*10,dy*t*10
                z=h*math.sin(t*1.9)
                line(prev,(x,y,z),plant[1 if j>3 else 0])
                if j>2 and j%2:
                    for sign in (-1,1):
                        w=sign*(4-j*.25)
                        tip=(x-dy*w+2*dx,y+dx*w+2*dy,z+1)
                        line((x,y,z),tip,plant[1]);line((x,y,z+1),tip,plant[2])
                prev=x,y,z
    elif form=='caps':
        for x,y,h,r in [(0,2,9,4),(4,-2,6,3),(-4,-3,4,2)]:
            for z in range(h):disk(x,y,z,1,wood[2:5])
            for j in range(3):
                disk(x,y,h-1+j,r-j,[plant[0],plant[3],plant[3]])
            for _ in range(r):
                u,v=rng.randint(-r+2,r-2),rng.randint(-r+2,r-2)
                if (x+u,y+v,h+1) in vox:dot(x+u,y+v,h+1,plant[4])
    elif form in ('shelf','timber'):
        # Bracket fungi on the broken end of a root, or an abandoned mine brace.
        for z in range(15):
            disk(0,0,z,4 if z<3 else 3,wood,z==14)
        for x in range(-2,3):
            for y in range(-2,3):
                for z in range(15,15+rng.randrange(4)):dot(x,y,z,wood[3+(x%2)])
        if form=='shelf':
            for x,y,z in [(-3,-2,11),(3,-2,7),(-2,3,5),(0,-4,3)]:
                disk(x,y,z,3,plant[2:5],True)
                disk(x,y,z+1,2,[plant[3]]*3)
            leaves(5,5,1)
        else:
            for z in [3,11]:disk(0,0,z,4,metal)
            line((-7,0,15),(7,0,15),wood[1],1)
    elif form=='cactus':
        for x,y,z0,h in [(0,0,0,16),(-5,0,7,13),(5,1,4,9)]:
            if x:line((0,0,z0),(x,y,z0),plant[1],1)
            for j in range(z0,h):disk(x,y,j,2,plant,j==h-1)
        disk(0,0,16,1,plant[2:5],True)
    else: raise ValueError(form)
    w=2*max(abs(pos[0]) for pos in vox)+1
    d=2*max(abs(pos[1]) for pos in vox)+1
    h=max(pos[2] for pos in vox)+1
    data=bytearray(w*d*h*3)
    for (x,y,z),c in vox.items():
        pos=3*((z*d+y+d//2)*w+x+w//2)
        data[pos:pos+3]=c
    assert min(z for x,y,z in vox)==0 and max(w,d,h)<=32
    return struct.pack('<3i',w,d,h)+data

def main():
    parser=argparse.ArgumentParser(description=__doc__)
    parser.add_argument('--output',type=Path,default=Path(__file__).resolve().parents[1]/'mods/zz-nova-fieldcraft/models/cave-growth')
    directory=parser.parse_args().output
    for look,k,hue,form in slots():
        name=directory/f'{look:02d}-{k}.cub'
        if not name.is_file():raise FileNotFoundError(name)
        data=sculpt(look,k,hue,form)
        if name.read_bytes()!=data:
            # Runtime build stages can share hard links with source models.
            temp=name.with_suffix('.cub.tmp')
            with temp.open('xb') as f:f.write(data)
            temp.replace(name)

if __name__=='__main__':
    main()
