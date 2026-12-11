"""Build the two apothecary flasks and four open regional tea cups."""
from grove_models import Cub

def vigor():
    m=Cub(19,11,15)
    for z in range(10):
        w=13 if z in (0,9) else 17
        m.cross_section((19-w)//2,1,z,w,9,1,(202+z*3,117+z*4,35))
    for x in (5,13):
        m.cross_section(x,0,1,3,11,8,(208,184,126))
        m.box(x,2,9,3,7,1,(239,215,155))
    m.box(1,0,3,17,1,2,(120,73,40));m.box(1,10,3,17,1,2,(137,85,42))
    m.cross_section(7,3,10,5,5,3,(150,89,33));m.cross_section(6,2,13,7,7,2,(222,191,129))
    return m

def focus():
    m=Cub(11,11,20)
    for z,r in enumerate((2,3,3,3,3,3,3,3,3,3,3,3,3,3,2,2,1,1,2,2)):
        color=(49,68,146) if z<3 else (52,78,180) if z<13 else (211,221,215) if z<16 else (120,91,59)
        m.cross_section(5-r,5-r,z,2*r+1,2*r+1,1,color)
    m.box(2,6,4,1,1,7,(102,127,218));m.box(8,5,10,1,1,6,(74,128,67))
    for x,z in ((8,15),(7,14),(9,14),(8,13)):
        m.box(x,6,z,2,2,2,(73,182,189))
    m.box(8,8,14,1,1,1,(227,185,66))
    return m

def cup(kind):
    """Leave real air volume inside each cup and under each side handle."""
    params={"woodland":(16,12,8,(107,71,44),(144,93,57),(156,83,39)),
            "savanna":(18,11,6,(206,154,68),(234,192,99),(160,110,40)),
            "emberroot":(13,13,10,(169,80,52),(216,119,75),(142,74,35)),
            "marsh":(11,11,15,(73,131,116),(110,164,143),(173,123,64))}
    w,d,h,body,rim,tea=params[kind]
    side=5 if kind in ("woodland","emberroot") else 2
    m=Cub(w+2*side,d+2,h+4)
    for z in range(h):
        inset=max(0,3-z) if kind=="savanna" else (h-1-z)//4 if kind=="marsh" else int(z<2)
        for x in range(side,side+w):
            for y in range(1,d+1):
                nx=abs(x-side-(w-1)/2)/((w-1)/2-inset)
                ny=abs(y-(d+1)/2)/((d-1)/2-inset)
                edge=max(nx,ny,(nx+ny)/1.52)
                fill=h-(2 if kind=="savanna" else 3)
                if edge>1.02 or (z>fill and edge<.72):continue
                color=body
                if z==h-1:color=rim
                elif z==fill and edge<.73:color=tea
                elif kind=="emberroot" and z<=2:color=(79,71,66)
                elif kind=="marsh" and z in (2,8):color=(213,187,125)
                elif kind=="marsh" and (x+2*y)%4==0:color=(53,109,102)
                elif kind=="woodland" and (x+y)%5==0:color=(86,57,39)
                m.box(x,y,z,1,1,1,color)
    if kind in ("woodland","emberroot"):
        x,y=side+w-2,d//2
        m.box(x,y,1,side+1,3,2,body);m.box(x+side-1,y,2,2,3,h-3,body);m.box(x,y,h-2,side+1,3,2,rim)
    if kind=="savanna":
        for x in (0,side+w-1):m.box(x,d//2,h-3,3,3,2,rim)
        for x,y in ((7,4),(13,6)):m.cross_section(x,y,h-1,4,3,1,(112,150,67))
    elif kind=="woodland":
        m.box(side+8,2,h-1,1,1,3,(73,112,50));m.box(side+9,2,h,2,2,2,(116,160,61));m.box(side+6,2,h,2,2,1,(143,171,72))
    elif kind=="marsh":
        x,y=side+7,d-2
        for dx,dy in ((1,0),(-1,0),(0,1),(0,-1)):
            m.box(x+dx*2,y+dy*2,h-1,2,2,2,(177,136,192))
        m.box(x,y,h,2,2,1,(224,179,90))
    return m

VESSELS={"vigor-tonic":vigor,"focus-draught":focus,
         **{kind+"-tea":(lambda kind=kind:cup(kind)) for kind in ("woodland","savanna","emberroot","marsh")}}
