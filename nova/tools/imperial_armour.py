"""Sculpt the four Empire rewards on the Alpha chest joint."""
from asset_paths import runtime_path
from grove_models import Cub

OUT=runtime_path("wollay-items")/"models"
AIR=(0,0,0)

def shell(m,x,y,z,width,depth,height,color,lip=1):
    m.cross_section(x,y,z,width,depth,height,color)
    if width>2*lip and depth>2*lip:
        m.box(x+lip,y+lip,z,width-2*lip,depth-2*lip,height,AIR)

def steel():
    m=Cub(15,10,13)
    dark=(68,80,96);iron=(104,123,140);edge=(162,180,184);light=(187,196,189)
    shell(m,2,2,2,11,6,9,dark)
    # Raised breast narrows to a central ridge; leather holds the tassets behind it.
    for x in range(1,14):
        d=abs(x-7);bottom=4+d//3;front=0 if d<=2 else 1 if d<=4 else 2
        m.box(x,front,bottom,1,2,10-bottom,iron if d>1 else (130,148,159))
        m.box(x,front,9,1,2,1,edge if d>2 else light)
        if d<5:m.box(x,front,6+d//2,1,1,1,(142,159,166))
    shell(m,1,1,2,13,8,2,iron)
    shell(m,2,1,4,11,8,1,(94,73,57))
    m.box(6,0,4,3,2,2,(201,159,88));m.box(7,0,5,1,1,1,(102,78,56))
    for x in (2,8):
        m.box(x,1,0,5,2,2,iron);m.box(x,1,1,5,1,1,edge)
    for x in (1,11):
        m.box(x,2,9,3,6,2,iron);m.box(x,2,10,3,4,1,edge)
    shell(m,3,2,10,9,6,2,dark);shell(m,3,2,12,9,6,1,edge)
    return m

def filament():
    m=Cub(13,10,16)
    blue=(44,65,86);shade=(32,47,66);fold=(58,84,105);thread=(128,177,180);clasp=(175,151,93)
    shell(m,1,2,5,11,6,8,blue)
    for x in range(1,12):
        offset=abs(x-6);end=2 if x<=4 else 0 if x>=8 else 5
        # Two rear tails rest at different heights; the diagonal seam physically
        # crosses their fold and the higher front lies clear of the thighs.
        for z in range(end,13):
            back=7+int(z<6)+int(z<3 and x>=8)
            m.box(x,back-1,z,1,2,1,fold if x in (3,4,9) else shade if x==7 else blue)
            if z==end or z==x: m.box(x,back,z,1,1,1,thread if z==x else fold)
        if offset<=4:m.box(x,1,4+(offset//3),1,2,8-(offset//3),blue)
        if offset<=4:m.box(x,1,4+offset//3,1,2,1,fold)
        if x in (3,8):m.box(x,1,5,1,1,4,fold)
        if offset<=4:m.box(x,1,8+x//2,1,2,1,thread)
    shell(m,2,2,12,9,6,2,fold);shell(m,3,2,14,7,6,1,blue)
    for x in (2,9):m.box(x,2,13,2,5,2,fold)
    m.box(8,1,11,2,2,2,clasp)
    return m

def rivet():
    m=Cub(13,9,11)
    leather=(104,65,53);dark=(70,46,43);trim=(145,87,61);brass=(178,138,91)
    shell(m,1,1,3,11,7,6,leather)
    for x in (1,5,9):
        z=0 if x!=5 else 1
        m.box(x,1,z,3,2,4-z,trim);m.box(x,1,z,3,1,1,dark)
        m.box(x+1,0,z+2,1,2,1,brass)
        m.box(x,6,z+1,3,2,3,leather)
    for z in (4,6,8):
        for x in range(2+(z//2)%2,12,3):
            m.box(x,1,z,1,1,1,brass);m.box(x,7,z,1,1,1,trim)
    for z in range(3,10):
        x=2+z-3;m.box(x,0,z,2,2,1,dark)
    m.box(6,0,6,2,1,2,brass);m.box(6,0,7,1,1,1,leather)
    for x in (1,9):m.box(x,2,9,3,5,2,leather)
    for x in (0,10):
        m.box(x,3,2,3,3,3,dark);m.box(x,3,4,3,3,1,trim)
    return m

def mail():
    m=Cub(13,9,14)
    links=[(112,125,137),(128,139,149),(87,101,117),(148,157,161)]
    leather=(98,73,56);buckle=(187,151,93)
    shell(m,1,2,3,11,5,8,links[2])
    for x in range(1,12):
        hem=(abs(x-6)//2)%2 + (2 if abs(x-6)<=1 else 0)
        for z in range(hem,11):
            relief=(x+(z//2%2)*2)%4
            shade=links[(1 if relief==1 else 0) if z%2 else 2 if relief==0 else 3 if relief==1 else 1]
            for y in (1,7):
                m.box(x,y,z,1,1,1,shade)
                if z%2==0 and relief in (1,2):
                    m.box(x,y-1 if y==1 else y+1,z,1,1,1,shade)
    for x in (1,9):m.box(x,2,10,3,5,2,leather)
    shell(m,2,2,11,9,5,2,leather)
    for x in range(2,11):
        z=6+abs(7-x)*2//3
        m.box(x,0,z,1,2,2,leather)
    m.box(6,0,6,3,2,2,buckle);m.box(7,0,7,1,1,1,leather)
    return m

if __name__=="__main__":
    OUT.mkdir(parents=True,exist_ok=True)
    for sculpt in (steel,filament,rivet,mail):
        model=sculpt()
        # Sculpting rows face the reader. Alpha's chest front faces positive Y.
        stride=model.w*3
        rows=[model.pixels[i:i+stride] for i in range(0,len(model.pixels),stride)]
        model.pixels=bytearray().join(row for z in range(model.h)
                                      for row in reversed(rows[z*model.d:(z+1)*model.d]))
        model.save(OUT,sculpt.__name__,prefix="")
