"""Living socket study. The original rig still supplies the body and every animated joint."""
from math import cos, pi, sin
from field_voxels import Carving
from field_specimens import BONE, BRASS, COAL, FELT, GLASS, GOLD, HONEY, IVORY, LEAF, LICHEN, PEAT, PURPLE, RUST, WATER


def mounted(index, palette, occupied):
    t,k=divmod(index,10); dark,mid,light=palette
    s=Carving((17,15,12));s.update(occupied)
    def paired(points,color):
        for side in (-1,1):s.line([(x*side,y,z,r) for x,y,z,r in points],color)
    def tips(points,c):
        for p in points:s.bead(p,(1.15,1.25,1.15),c)
    if index in (6,16,26,36,46,56,66,76,86,96):
        # Wings have closed roots and different spans, veins, edges and holes.
        shape=((7,-3,5,3.2),(6,-2,6,2.2),(8,-5,4,1.4),(7,-4,5,2.8),
               (7,-3,7,3.4),(6,-4,6,2.3),(8,-4,3,1.45),(7,-5,8,1.55),
               (7,-2,4,1.8),(8,-4,5,2.6))[t]
        span,back,h,width=shape
        for sign in (-1,1):
            for n in range(8):
                u=n/7; x=sign*(1+u*(span-1)); y=1+u*(back-1); z=2+u*(h-2)
                local=width*(.38+.62*sin(pi*u))
                s.bead((x,y,z),(1.25,local,.9),GLASS if t==0 else mid)
                if n%2==0:s.line([(x,y-local,z,.68),(x,y+local,z+.5,.75)],light)
            s.line([(sign,0,2,1.25),(sign*span,back,h,1)],BRASS if t==1 else light)
        if t==1:
            s.ring((0,-1,6),(3,3),.95,BRASS)
            for a in range(6):
                theta=a*pi/3;s.bead((3.6*cos(theta),-1,6+3.6*sin(theta)),(.9,1,.9),light)
        elif t==5:s.bead((0,-1,5),(2.4,2,2.4),RUST);tips([(0,-3,5)],GOLD)
        elif t==7:paired([(2,-.5,3.2,1.2),(5,-3,6.4,1.05),(6,-6,9,.65)],COAL)
        elif t in (0,9):
            paired([(1,2,2,1.1),(3,4,4,.8),(5,5,4,.65)],light)
    elif index in (15,35,45,55,57,59,69,77,87):
        if index==15:
            s.bead((0,0,5),(5.0,4.3,3.9),(171,124,52));paired([(2,-4,4,1),(3,-1,8,1),(2,3,5,1)],PEAT)
            s.bead((0,3,8),(2,1.6,1.2),BRASS)
        elif index==35:
            for y in (-4,-1,2,4):s.ring((0,y,6),(4.8,2.6),1.05,PEAT)
            tips([(-2,0,7),(1,2,8),(2,-2,7)],HONEY)
        elif index==45:
            for x,y,z,r in ((0,0,5,4.4),(-3,2,4,2),(3,-2,3.5,2.2)):
                s.bead((x,y,z+2),(r,r*.85,r*.95),RUST)
                for dx in (-1,1):s.bead((x+dx,y-r*.62,z+2),(1.05,1.4,1.15),dark)
        elif index==55:
            # The socket-scaled stitched Parchment Mite was previously fitted
            # to the occupied Snout Beetle head. Keep its high exterior face.
            tips([(-4,-2,6),(4,1,6)],(190,133,73))
        elif index==57:
            s.bead((0,0,6),(4.1,3.8,3.5),(81,62,105))
            paired([(2,1,7,1.5),(4,1,6,1.25),(5,3,3,1),(6,4,4,.7)],PURPLE)
            paired([(2,-2,6,1.6),(4,-3,5,1),(6,-4,6,.85)],PURPLE)
        elif index==59:
            s.bead((0,0,5),(3.6,3,3.6),FELT);s.line([(0,0,6,1.35),(0,1,9,1),(1,1,10,.7)],COAL)
            s.line([(0,1,9,1.3),(1,1,11,.75)],HONEY)
        elif index==69:
            paired([(1,0,2,1.7),(3,-1,4,1.6),(5,-1,7,1),(5,1,9,.7)],PEAT)
            s.bead((0,0,6),(2.3,2.2,2.8),HONEY)
        elif index==77:
            paired([(2,0,4,1.35),(3,-.5,8,1.1),(4,-1,10,.8)],FELT)
            tips([(-4,-1,10),(4,-1,10)],GLASS)
        elif index==87:
            s.bead((0,0,5),(4.5,3.2,3),mid)
            paired([(2,-2,4,1.25),(3,-1,7,1.05),(2,2,7,.8)],BONE)
    elif index in (19,29,39,49,79,89,99):
        if index in (19,29):
            for side in (-1,1):
                for y in (-3,0,3):
                    x=side*(3 if index==19 else 4)
                    s.box((x-1,y-1,4),(x+1,y+1,7 if index==19 else 6),BRASS if index==19 else BONE)
            if index==19:s.ring((0,-1,6),(3.1,3.1),1,BRASS)
            else:s.line([(0,-5,3,1.5),(0,1,8,1.45),(0,5,5,.8)],IVORY)
        elif index in (39,99):
            s.bead((0,0,2.8),(5.4,4,2.7),PEAT)
            for x,y in ((-3,-2),(2,-2),(-2,2),(3,2)):
                s.line([(x*.45,y*.5,2,1.55),(x,y,5,1.4),(x*1.4,y,8,1)],WOOD)
                if index==39:s.bead((x*1.35,y,8),(2.4,1.6,1.3),LICHEN)
            if index==99:
                for r in (1.5,3.3):s.ring((0,0,5),(r,r*.8),.8,BONE,True)
        elif index==49:
            for x,y,h in ((0,-1,9),(-3,0,7),(3,2,6)):
                s.line([(x,y,1,2),(x,y,h,1.1)],FELT)
                s.bead((x,y,h),(2.2,1.95,1.2),RUST)
        elif index==79:s.bead((0,0,6),(4.5,3.8,3.6),GLASS);s.bead((1,-2,6),(1.3,3.1,1.3),None)
        else:
            paired([(1,0,2,2.05),(3,0,5,1.65),(4,1,7,1.3),(7,1,9,.75)],mid)
            s.bead((0,0,4),(2.4,2.1,3),GOLD)
    else:
        # Accents follow actual surviving exterior voxels. This retains the
        # original socket fit while adding mineral faces, hide or feather edges.
        top={}
        for x,y,z in occupied:top[x,y]=max(z,top.get((x,y),0))
        coat=(GLASS,BRASS,IVORY,LICHEN,RUST,FELT,LEAF,GLASS,GOLD,LINEN)[t]
        for (x,y),z in top.items():
            along=x if k in (1,3,5) else y
            edge=any((x+u,y+v) not in top for u,v in ((0,1),(0,-1),(1,0),(-1,0)))
            if z>=2 and ((edge and along%4==k%4) or (y in (-1,3) and abs(x)==1 and k in (0,4,8))):
                s[x,y,z]=coat
        if k==0 and t in (1,3,5,7,9):
            paired([(1,0,2,1),(2,2,4,.9),(3,4,6,.7)],coat)
        elif k==3 and t in (2,6,8,9):
            # Narrow head plumage stays recognizable at the normal camera.
            paired([(1,1,2,1.4),(2,-1,5,1.35),(3,-4,8,.8)],BONE if t==6 else coat)
        elif k==4 and t in (0,2,3,8,9):
            paired([(1,0,2,1.5),(3,-1,5,1.3),(5,-2,7,.95),(6,-1,9,.65)],BONE if t in (2,9) else coat)
        elif k==8 and t in (0,3,6,7,8,9):
            for side in (-1,1):s.bead((side*3,1,3),(1.8,2.1,1.35),coat)
    return s


WOOD=(124,92,65)
LINEN=(211,194,152)
