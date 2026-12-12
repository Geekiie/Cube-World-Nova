"""Bake rigid mineral deposits into the existing six growth slots per mineral floor."""
import random, math, struct
from pathlib import Path

ROOT=Path(__file__).resolve().parents[1]/'mods/zz-nova-fieldcraft/models/cave-growth'
# shadow, body, sun face, tip, habit
rocks={
4:('403b39','836c5d','b6a092','ebd4c2','drip'),
10:('564941','a89776','cebc97','eee0bd','plate'),
13:('612d19','bc5719','ee9e29','ffe395','prism'),
17:('463332','946044','d29749','f5ce89','block'),
27:('545569','afaec4','e1dbdf','fffaf1','block'),
34:('382347','663f97','ad74ea','ebccff','prism'),
44:('241f2b','443541','893f2d','f38a42','column'),
45:('254368','5491ba','a1dbec','e1feff','blade'),
52:('312f36','66554d','a47b55','dde0d4','block'),
53:('30676d','4baea8','87dacf','d7ffe3','blade'),
72:('241936','48327d','8a68c2','dfb6fa','plate'),
76:('222c64','3865a4','63cdea','defff9','prism'),
77:('2c1823','5b2735','bd4332','fcba4b','column'),
95:('3b578d','72a3de','b3daf3','effaff','column'),
98:('2a2536','645578','9a859c','f7c994','blade')}
def model(look,kind):
    *palette,form=rocks[look]
    colors=[bytes.fromhex(s) for s in palette]
    rng=random.Random(look*101+kind)
    h=[10,15,20,8,26,23][kind]
    w=[13,15,19,9,23,25][kind]
    vox=bytearray(w*w*h*3)
    def paint(x,y,z,co):
        if 0<=x<w and 0<=y<w and 0<=z<h:
            i=((z*w+y)*w+x)*3
            vox[i:i+3]=co
    mid=w//2
    for x in range(w):
        for y in range(w):
            if math.hypot(x-mid,y-mid)<w*.31+rng.random():
                for z in range(rng.randint(1,2)):paint(x,y,z,colors[rng.randrange(2)])
    n=[3,4,5,2,5,8][kind]
    for j in reversed(range(n)):
        a=2*math.pi*j/n+rng.random()*.4
        dx,dy=math.cos(a),math.sin(a)
        height=h if j==0 else int(h*rng.uniform(.36,.81))
        radius=max(1.4,w*(.156 if j==0 else .104))
        if form=='plate':height=max(4,int(height*.62))
        for z in range(height):
            t=z/max(1,height-1)
            side=(w*.18+z*.21 if j else z*.08)
            if form in ('block','column'):side=w*.2 if j else 0
            cx,cy=mid+round(dx*side),mid+round(dy*side)
            taper=max(.22,min(1,(1-t)*3.6))
            if form=='drip':taper=1.28-t
            if form in ('block','column','plate'):taper=1
            r=radius*taper
            for x in range(-6,7):
                for y in range(-6,7):
                    u,v=x*dx+y*dy,y*dx-x*dy
                    if form=='blade':u*=2;v*=.77
                    if form=='plate':u*=.68;v*=1.4
                    d=max(abs(u),abs(v))
                    if form not in ('block','plate'):d+=.46*min(abs(u),abs(v))
                    if d>r:continue
                    face=1 if u>0 else 0
                    if v>.35*r:face+=1
                    if t>.76 or z==height-1:face+=1
                    if form=='column' and t<.82:face=min(1,face)
                    paint(cx+x,cy+y,z,colors[min(face,3)])
    return struct.pack('<iii',w,w,h)+vox
if __name__=='__main__':
    for look in rocks:
        for kind in range(6):
            (ROOT/f'{look:02}-{kind}.cub').write_bytes(model(look,kind))
