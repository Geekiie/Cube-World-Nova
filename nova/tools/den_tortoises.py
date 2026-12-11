"""Tortoise bodies for the wolf/panther-rig den tortoises: a low domed shell with scutes over a pale
plastron, a blunt beaked head on a neck, four stubby clawed legs and a short tail."""
import math,struct,sys,os
OUT=sys.argv[1]
def shade(c,f): return tuple(max(1,min(255,int(round(k*f)))) for k in c)
class M:
    def __init__(s,w,d,h): s.w,s.d,s.h=w,d,h; s.v={}
    def put(s,x,y,z,c):
        if 0<=x<s.w and 0<=y<s.d and 0<=z<s.h: s.v[(x,y,z)]=c
    def save(s,name):
        b=bytearray(struct.pack('<3i',s.w,s.d,s.h))
        for z in range(s.h):
            for y in range(s.d):
                for x in range(s.w): b+=bytes(s.v.get((x,y,z),(0,0,0)))
        open(os.path.join(OUT,name),'wb').write(bytes(b))
def body(p):
    W,D,H=18,22,11; m=M(W,D,H); cx,cy=(W-1)/2,(D-1)/2
    # plastron: a flat pale underside, z0..1; rim (marginal scutes) z2; dome z3..10
    for x in range(W):
        for y in range(D):
            u,v=(x-cx)/(W/2-.2),(y-cy)/(D/2-.2); r=math.hypot(u,v)
            if r<=.80:
                m.put(x,y,0,p['belly']); m.put(x,y,1,shade(p['belly'],.92))
            if r<=1.0:
                m.put(x,y,2,p['rim'] if r>.84 else p['skin'])
            # dome height
            if r<=.93:
                top=3+int(round(7.2*math.sqrt(max(0,1-(r/.93)**2))))
                for z in range(3,min(H,top+1)):
                    m.put(x,y,z,p['shell'])
    # scute pattern on the surface: dark seams between plates, lighter plate centres
    def surface(x,y):
        for z in range(H-1,2,-1):
            if (x,y,z) in m.v: return z
        return None
    for x in range(W):
        for y in range(D):
            z=surface(x,y)
            if z is None or z<3: continue
            dx,dy=x-cx,y-cy
            # vertebral row (centre strip) and costal plates each side
            row=int((y+1)//5); seamY=(y+1)%5==0
            central=abs(dx)<=2.5
            seam=seamY or abs(abs(dx)-3)<.6 or (not central and abs(abs(dx)-6.5)<.6 and False)
            if seam: c=p['seam']
            else:
                # plate centre highlight
                py=((y+1)%5)-2.5
                px=dx if central else abs(dx)-5.2
                c=p['plate'] if abs(py)<=1 and abs(px)<=1.2 else p['shell']
            for zz in range(z,2,-1):
                if (x,y,zz) in m.v and ((x+1,y,zz) not in m.v or (x-1,y,zz) not in m.v or (x,y+1,zz) not in m.v or (x,y-1,zz) not in m.v or zz==z):
                    m.put(x,y,zz,c if zz==z or not seam else p['seam'])
    # marginal rim notches
    for x in range(W):
        for y in range(D):
            if m.v.get((x,y,2))==p['rim'] and (x+y)%3==0: m.put(x,y,2,shade(p['rim'],.8))
    for (x,y,z,c) in p.get('growth',[]): 
        zz=surface(x,y)
        if zz: 
            for k in range(z): m.put(x,y,min(H-1,zz+1+k),c)
    return m
def head(p):
    W,D,H=8,12,8; m=M(W,D,H); cx=(W-1)/2
    # neck: y0..5, a tube low in the box; skull y5..11 with a beak
    for y in range(0,6):
        for x in range(W):
            for z in range(H):
                if ((x-cx)/2.1)**2+((z-2.6)/2.1)**2<=1: m.put(x,y,z,p['skin'] if (y%2) else shade(p['skin'],.9))
    for y in range(5,12):
        t=(y-5)/6
        rx=3.4-1.4*t*t; rz=3.0-1.2*t*t; cz=3.2-.4*t
        for x in range(W):
            for z in range(H):
                if ((x-cx)/rx)**2+((z-cz)/rz)**2<=1: m.put(x,y,z,p['skin'])
    # crown patch, eyes, beak
    for y in range(6,10):
        for x in (3,4): 
            for z in range(H-1,-1,-1):
                if (x,y,z) in m.v: m.put(x,y,z,shade(p['skin'],.78)); break
    for x in (1,6):
        for z in (4,):
            m.put(x,8,z,(18,16,14)); m.put(x,8,z+1,shade(p['skin'],.75))
    for x in range(W):
        for z in range(H):
            for y in (10,11):
                if (x,y,z) in m.v and z<=3: m.put(x,y,z,p['beak'])
    return m
def leg(p,front):
    W,D,H=5,8,9; m=M(W,D,H)
    # a short thick column under the shell (top 4 rows hidden inside it), a broad foot with claws forward
    for z in range(1,H):
        for x in range(W):
            for y in range(1,6):
                if ((x-2)/2.3)**2+((y-3)/2.4)**2<=1: m.put(x,y,z,p['skin'] if z%2 else shade(p['skin'],.88))
    for x in range(W):
        for y in range(1,7):
            m.put(x,y,0,shade(p['skin'],.8)); m.put(x,y,1,shade(p['skin'],.86))
    for x in (0,2,4): m.put(x,7,0,p['claw'])
    if front:
        for z in (2,3,4): m.put(2,6,z,shade(p['skin'],.72))  # scale ridge on the forelimb
    return m
def tail(p):
    W,D,H=4,6,5; m=M(W,D,H)
    for y in range(D):
        r=1.9*(y+1)/D
        for x in range(W):
            for z in range(H):
                if ((x-1.5)/max(.6,r))**2+((z-1.5)/max(.6,r*.9))**2<=1: m.put(x,y,z,p['skin'])
    return m
P={
 'den-root-shellback':dict(shell=(112,80,48),plate=(150,112,66),seam=(58,40,26),rim=(140,104,62),belly=(198,170,118),skin=(122,112,74),beak=(206,186,130),claw=(232,220,190),
    growth=[(4,6,2,(92,66,40)),(4,7,1,(92,66,40)),(13,14,2,(92,66,40)),(12,14,1,(92,66,40)),(9,10,1,(96,130,58)),(8,11,1,(96,130,58)),(5,15,1,(96,130,58))]),
 'den-mossback-tortoise':dict(shell=(74,94,52),plate=(104,128,66),seam=(38,50,30),rim=(120,112,70),belly=(196,180,124),skin=(110,122,70),beak=(210,196,134),claw=(232,224,190),
    growth=[(x,y,1,(88,150,58)) for x,y in ((6,5),(7,5),(8,6),(10,9),(11,9),(11,10),(5,13),(6,14),(9,16),(10,16),(12,6),(7,10))]+[(8,10,2,(230,214,120)),(11,14,2,(230,214,120))]),
 'den-snapping-turtle':dict(shell=(58,86,84),plate=(84,118,112),seam=(28,44,46),rim=(70,100,96),belly=(176,192,170),skin=(78,108,100),beak=(214,206,160),claw=(226,226,206),
    growth=[(8,y,2,(40,62,62)) for y in (3,8,13,18)]+[(9,y,2,(40,62,62)) for y in (3,8,13,18)]+[(4,y,1,(40,62,62)) for y in (6,11,16)]+[(13,y,1,(40,62,62)) for y in (6,11,16)]),
}
for name,p in P.items():
    body(p).save('vb-%s-body.cub'%name); head(p).save('vb-%s-head.cub'%name)
    leg(p,True).save('vb-%s-hand.cub'%name); leg(p,False).save('vb-%s-foot.cub'%name); tail(p).save('vb-%s-tail.cub'%name)
print('ok')
