"""Ten regional workshops. Inventory solids keep the original 17 by 13 by 18 box."""
from math import cos, sin, pi
from field_voxels import Carving
from field_specimens import BONE, BRASS, COAL, FELT, GLASS, GOLD, HONEY, IVORY, LEAF, LICHEN, PEAT, RUST, WATER

IRON=(125,134,143); STEEL=(181,195,196); WOOD=(126,91,61); LINEN=(207,190,153)
FOODS=((190,169,121),(192,140,73),(173,149,100),(149,129,76),(163,90,65),
       (134,100,68),(140,148,70),(186,167,123),(195,157,91),(172,128,74))


def ware(region,form,palette):
    s=Carving((17,13,18)); dark,body,edge=palette; t=region
    trim=(GLASS,BRASS,IVORY,LICHEN,RUST,FELT,LEAF,STEEL,GOLD,LINEN)[t]
    def stroke(path,c):s.line(path,c)
    def studs(points,c=trim):
        for x,y,z in points:s.bead((x,y,z),(.9,1.05,.95),c)
    def strap(z,half=2):s.box((-half,-2,z),(half,1,z),LINEN)
    def grip():
        stroke([(0,0,1,1.5),(0,0,9,1.3)],WOOD)
        for z in (2,4,6):strap(z,1)
    def shield():
        # Each silhouette follows the piece that supplies the regional shield.
        if t==7:
            s.ring((0,0,8.5),(5.5,7),1.2,WOOD)
            for x in (-3,0,3):stroke([(x,0,3,.7),(-x,0,14,.7)],LINEN)
            for z in (5,8,11):stroke([(-4,0,z,.8),(4,0,z+.5,.8)],LINEN)
        elif t==1:
            s.ring((0,0,8.2),(5.2,5.2),1.4,BRASS);s.bead((0,0,8),(1.8,1.6,1.8),IRON)
            for i in range(8):
                a=i*pi/4;stroke([(1.1*cos(a),0,8+1.1*sin(a),1),(4.6*cos(a),0,8+4.6*sin(a),1)],BRASS)
                s.bead((6.4*cos(a),0,8+6.4*sin(a)),(1.2,1.4,1.25),body)
        elif t==0:
            s.ring((0,0,8.4),(5.9,6.1),1.0,IRON)
            for x in (-3,0,3):s.face([(x-1,4),(x+1,3),(x+2,9),(x+1,14),(x-1,12)],0,GLASS if x!=0 else body,2)
            stroke([(-5,-1,8,.9),(0,-2,9,1.2),(5,-1,8,.9)],STEEL)
        elif t==2:
            for j,x in enumerate((-5,-2,1,4)):
                s.box((x,0,3+abs(j-1)),(x+2,2,13-abs(j-1)),WOOD if j%2 else body)
            for z in (5,11):s.box((-5,-1,z),(6,0,z+1),IRON)
            studs([(-4,-1,6),(5,-1,6),(-4,-1,11),(5,-1,11)])
        elif t==4:
            for pts,col in [([(-6,6),(-4,13),(0,15),(0,9),(-2,5)],RUST),([(1,9),(1,15),(5,12),(6,8)],edge),([(-6,5),(-1,6),(3,8),(6,7),(2,2),(-2,2)],body)]:
                s.face(pts,0,col,3)
            stroke([(-3,-1,4,1.1),(-1,-1,7,1),(1,-1,9,.9),(2,-1,13,.8)],GOLD)
        elif t==5:
            s.face([(-6,5),(-6,13),(-3,15),(4,15),(6,12),(6,5),(3,2),(-3,2)],0,body,3)
            for z in (4,12):s.box((-5,-1,z),(5,0,z+1),BRASS)
            for x in (-3,3):s.box((x,-2,12),(x+1,1,14),IRON)
            s.box((-1,-2,7),(1,-1,10),BRASS);studs([(-5,-1,6),(5,-1,6),(-4,-1,11),(4,-1,11)])
        elif t==8:
            s.bead((0,1,8.3),(5.9,2.1,6.9),PEAT)
            s.bead((0,-.6,8.8),(5.35,2.1,6.25),GOLD)
            stroke([(0,-1,2,1),(0,-2.8,7,1.1),(0,-2.6,12,1),(0,-1,15,.7)],BRASS)
            for z in (5,9,12):
                for side in (-1,1):stroke([(side*.6,-2,z,1),(side*3.8,-1.5,z+1,.8)],edge)
        elif t==6:
            s.bead((0,0,8),(5.5,2.3,6.5),PEAT)
            s.ring((0,-.3,8),(5.8,6.7),1.05,LINEN)
            for z in (4,7,10):
                s.box((-4,-2,z),(4,-2,z),dark)
            for x,z in ((-2,5),(2,8),(-1,11)):s.box((x,-2,z),(x,-2,z+1),dark)
        else:
            # Bark, sod and woven hazel retain open edges and exposed ties.
            for j,x in enumerate((-5,-3,-1,1,3,5)):
                stroke([(x*.58,0,2,1.4),(x,0,6,1.5),(x,0,12.5-abs(x)*.22,1.45),(x*.76,0,15-abs(x)*.45,1.2)],PEAT if t==6 else WOOD)
            for z in ((5,7,11) if t==6 else (4,8,12)):
                stroke([(-5,-.6,z,.95),(-2,-1.6,z+1,1.1),(1,-.5,z,1),(4,-1.2,z+1,.95)],LICHEN if t==3 else edge)
            if t==3:s.bead((2,-1.5,12),(2,1,1.6),LEAF)
        stroke([(-3,3,7,1),(-2,4,8,1.05),(2,4,8,1.05),(3,2,9,1)],WOOD)
    if form==0:
        grip()
        blades=(
            [(-2,7),(-2,13),(2,17),(2,9)], [(-2,7),(-2,12),(4,16),(2,11),(2,8)],
            [(-1,7),(-1,14),(1,17),(2,10)], [(-1,7),(-4,13),(-1,16),(0,13),(3,11),(2,8)],
            [(-2,7),(-2,12),(1,16),(3,14),(2,9)], [(-1,7),(0,16),(1,17),(2,8)],
            [(-2,8),(-4,12),(-1,12),(3,16),(3,12),(1,8)], [(-1,7),(-1,13),(-5,12),(-7,10),(-5,14),(1,16),(6,13),(2,13),(1,7)],
            [(-1,7),(-1,13),(5,16),(3,12),(2,9)], [(-2,7),(-3,12),(2,17),(1,13),(3,13),(1,8)])
        s.face(blades[t],-1,body,3)
        stroke([(x,-1,z,r) for (x,z),r in zip(blades[t][:3],(.9,.75,.75))],STEEL)
        if t in (0,1,4,5,8):s.box((-3,-1,7),(3,1,8),trim)
        if t==1:studs([(-2,-1,9),(-2,-1,11),(-2,-1,13)],BRASS)
    elif form==1:shield()
    elif form in (2,8):
        shoes=form==2
        for side in (-1,1):
            x=side*3.7
            s.bead((x,.4,4.7),(2.3,2.5,3.25),body)
            if shoes:
                s.bead((x,-1.8,2.4),(2.5,3.1,1.7),dark)
                s.box((round(x)-2,-4,1),(round(x)+2,2,1),WOOD if t==9 else IRON)
                if t in (0,4,7):studs([(x-1,-3,0),(x+1,-3,0),(x,1,0)],IRON)
                if t in (1,2,4,6):s.box((round(x)-1,0,6),(round(x)+1,2,10+t%2),body)
                for z in (4,6):stroke([(x-1.6,-1.6,z,.72),(x+1.6,-1.6,z+1,.72)],trim)
            else:
                # These are carried gloves, with short fingers. The player's
                # independent bare Alpha hand socket is never extended.
                for n in range(3):stroke([(x+n-1,-1,5,1),(x+n-1,-1.6,7.2+(n==1),.72)],trim if t in (0,1,5) else body)
                stroke([(x+side,0,4,1.35),(x+side*2.5,-1,6,1)],body)
                s.box((round(x)-2,-2,2),(round(x)+2,1,3),trim)
            if t==8:s.face([(x-2,5),(x+2,5),(x+2.5,8),(x-1.5,7)],-2,trim,1)
    elif form in (3,9,11):
        pendant=form==3
        s.ring((0,0,8 if pendant else 6),(4.5 if pendant else 4.1,5.4 if pendant else 3.5),.85 if pendant else 1.17,STEEL if form==11 else trim)
        if form==11:
            # The paired silver loop is two linked bands, not the gold signet.
            s.ring((0,0,3),(3.3,2.6),.8,trim,True)
        z=2.8 if pendant else 10
        if t==1 or t==7:
            s.ring((0,-1,z),(2.1,1.8),.9,body)
            studs([(-2,-1,z),(0,-1,z+2),(2,-1,z),(0,-1,z-1)],BRASS if t==1 else IVORY)
        elif t in (0,4,8):s.face([(-2,z),(0,z-2),(2,z),(1.5,z+2),(0,z+3)],-1,body,2);studs([(0,-1,z+1)])
        elif t==5 and pendant:
            s.face([(-3,z-1),(-2,z+2),(0,z+3),(2,z+2),(3,z-1)],-1,BRASS,3);studs([(0,0,z-2)],IRON)
        elif t in (6,9) or form==11:
            for k in (-1,1):stroke([(k*2,0,z-1,1),(k,-1,z+2,1.15),(-k,0,z+1,.8)],body)
        else:s.bead((0,0,z),(2.5,1.4,1.75),body);studs([(0,-1,z+1)])
    elif form==4:
        grip()
        if t in (0,2,5,7):
            s.face([(-6,10),(-5,13),(-1,14),(2,13),(6,11),(5,10),(1,11),(-2,10)],-2,body,5)
            s.box((-6,-2,10),(-5,2,13),STEEL)
            if t==2:stroke([(2,0,12,1.55),(5,0,14,1.25),(6,0,15,.8)],trim)
        elif t in (3,6,9):
            stroke([(0,0,7,1.5),(-1,0,11,2.8),(1,0,14,2.45),(3,0,15,1.65)],WOOD)
            stroke([(0,-2,10,.85),(-1,-2,13,1),(2,-1,15,.75)],trim)
        else:
            s.box((-4,-2,10),(5,2,14),body)
            for x in (-4,3):s.box((x,-2,9),(x+1,2,15),trim)
        s.bead((0,0,9),(1.7,1.85,1),IRON)
    elif form in (5,13):
        pastry=(form==5 and t in (0,3,5,6,8,9)) or (form==13 and t==4)
        if pastry:
            s.bead((0,0,3.1),(5.8,4.4,1.5 if t==8 else 2.7),FOODS[t])
            for j,x in enumerate((-3,-1,2,4)):
                stroke([(x,-2,4,.65),(x-1,0,5.2 if t!=8 else 4.1,.85)],LINEN if t in (0,5) else RUST)
            if t==6 or form==13:
                for y in (-2,1):stroke([(-4,y,4.2,.8),(0,y+1,5.5,.85),(4,y,4.2,.8)],LINEN)
        elif form==5 and t==1:
            s.bead((0,0,3),(5.6,4.2,2.1),COAL)
            s.bead((0,0,4.5),(4.4,3.2,.9),HONEY)
            s.ring((0,0,4.7),(5.1,3.7),.72,IRON,True)
            stroke([(-4,2,4,1.15),(-6,3,5,1.1),(-7,4,5,.9)],WOOD)
            stroke([(1,0,5,.9),(2,1,7,1),(4,1,10,1)],WOOD)
        else:
            for z in range(1,7):s.bead((0,0,z),(2.8+z*.5,2.1+z*.42,.85),PEAT if z<4 else body)
            if form==13:
                # A paired broth: a deeper bowl, sunk liquid, floating herb and a
                # standing ladle, so it never shares the field pie's silhouette.
                broth=tuple(min(255,round(c*1.1)) for c in FOODS[t])
                s.bead((0,0,7.2),(5.4,4.1,.9),PEAT);s.ring((0,0,7.6),(5.9,4.5),.85,WOOD,True)
                # The broth fills the bowl to just under the rim, so it reads
                # as soup from the inventory's raised view and on the ground.
                s.bead((0,0,7.5),(4.7,3.5,.8),broth)
                for x,y in ((-2,-1),(2,1)):s.bead((x,y,8),(1,.8,.6),LEAF)
                stroke([(2,1,6.4,.9),(4,2,10,.8),(6,3,13,.8)],WOOD)
                s.bead((2,1,6.8),(1.4,1.2,.8),WOOD)
            else:
                s.bead((0,0,6.3),(5.3,4,1.05),FOODS[t]);s.ring((0,0,6.6),(5.8,4.4),.8,LINEN,True)
                for n,(x,y) in enumerate(((-3,-1),(1,2),(2,-2),(-1,0),(3,1))):
                    s.bead((x,y,7),((1.4 if t in (2,3,5) else .85),1,.9),[LICHEN,IVORY,RUST,HONEY][(n+t)%4])
    elif form==6:
        if t==0:
            s.face([(-6,3),(-4,6),(4,12),(7,13),(6,10),(0,5),(-4,3)],-1,GLASS,3)
            stroke([(-6,-1,3,1),(-1,-1,6,1),(6,-1,12,.7)],body)
            s.bead((-5,0,3),(1.5,1.5,1.2),BRASS)
        elif t in (1,5,7,8,9):
            s.ring((0,0,7),(5.4,4.1),1.1,body)
            for i in range(3+t%3):
                a=i*2*pi/(3+t%3);x,z=5*cos(a),7+4*sin(a)
                stroke([(x,0,z,1.4),(x+2*sin(a),0,z-2*cos(a),1.1),(x+2.5*sin(a),0,z-2.7*cos(a),.7)],trim)
        else:
            for side in (-1,1):
                stroke([(0,1,5,1.5),(side*3,0,6,1.65),(side*6,-2,9,1.1),(side*7,-3,10,.75)],body)
                if t==0 or t==4:s.face([(0,5),(side*5,6),(side*7,10),(side*3,8)],-1,trim,2)
            s.bead((0,1,5),(1.8,1.5,1.4),WOOD)
    elif form in (7,14):
        w=(3.1,3.7,3.4,3.1,3.7,2.9,3.3,3.5,3.7,3.15)[t]; tall=1 if form==7 else 2
        if t in (0,5,8) or form==14 and t%3==1:
            s.face([(-w,2),(-w,7),(-1.4,9+tall),(1.4,9+tall),(w,7),(w,2),(w-1,1),(-w+1,1)],-2,body,5)
        else:s.bead((0,0,5.3),(w,3.0,4.2+tall*.22),body)
        stroke([(0,0,8,1.9),(0,0,11+tall,1.45)],GLASS)
        s.box((-1,-1,11+tall),(1,1,12+tall),WOOD)
        s.ring((0,0,9+tall),(1.7,1.65),.7,trim,True)
        if t in (2,4,7) or form==14:
            for z in (3,6):s.ring((0,0,z),(w*.94,2.95),.75,LINEN,True)
        stroke([(-2,-2,4,.6),(-2,-2,7,.8)],GLASS)
    else:
        coat=form==10
        upper=[(-6,3),(-5,10),(-7,12),(-5,15),(-2,15),(-1,13),(1,13),(2,15),(5,15),(7,12),(5,10),(6,3)] if coat else [(-7,2),(-6,8),(-4,13),(-2,15),(2,15),(4,13),(6,8),(7,2),(3,3),(1,2),(-1,4),(-4,2)]
        s.face(upper,0,body,3)
        s.face([(-2,13),(0,10),(2,13),(2,15),(-2,15)],0,None,3)
        for side in (-1,1):stroke([(side*2,-1,13,1),(side*1.3,-1,9,.8),(side*(3 if coat else 5),-1,3,.85)],trim)
        if coat:s.box((-5,-1,5),(5,0,6),dark);studs([(1,-1,6),(2,-1,9)])
        if t in (0,1,2,4,6,7,9):
            for z in (4,7,10):
                for side in (-1,1):stroke([(side*2,-1,z,.85),(side*4.3,-1,z+.8,.78)],edge)
    if form in (2,8):
        for sign in (-1,1):
            x=sign*4
            if t==0:
                s.face([(x-2,4),(x,7),(x+2,5),(x,3)],-3,GLASS,2)
            elif t==1:
                s.box((x-2,-3,4),(x+2,-2,6),IRON);studs([(x-1,-3,5),(x+1,-3,5)],BRASS)
            elif t==2:
                s.ring((x,0,7),(2.2,2),.8,LINEN,True)
                if not shoes:stroke([(x-2,-1,4,.9),(x-2,-1,8,.8)],IVORY)
            elif t==3:
                stroke([(x-2,-2,3,1),(x,-3,5,.9),(x+2,-2,6,.8)],LEAF)
                s.bead((x+1,-2,7),(1.6,1,1.1),LICHEN)
            elif t==4:
                s.face([(x-2,3),(x-2,6),(x,8),(x+2,6),(x+1,3)],-3,RUST,2)
            elif t==5:
                s.box((x,-3,1),(x,-2,3),None)
                s.box((x-2,-3,6),(x-1,-2,8),FELT)
            elif t==6:
                for z in (3,5,7):stroke([(x-2,-2,z,.65),(x,-3,z+.7,.8),(x+2,-2,z,.68)],LINEN)
            elif t==7:
                for dx in (-1,1):
                    s.box((x+dx,-3,0),(x+dx,-2,2),STEEL)
                    if not shoes:s.box((x+dx,-2,6),(x+dx,-2,8),IVORY)
            elif t==8:
                s.face([(x-2,5),(x-2,7),(x+1,9),(x+2,6)],-3,GOLD,2)
            else:
                s.bead((x,-2,2),(2.6,2.8,1.8),WOOD)
                for dx in (-1,1):stroke([(x+dx,-3,3,.7),(x+dx,-3,5,.7)],LINEN)
    if form in (9,11):
        if t==0:s.face([(-2,10),(0,13),(2,10),(0,9)],-2,GLASS,2)
        elif t==1:s.box((-3,-1,9),(3,1,11),BRASS);s.box((-1,-2,10),(1,0,11),IRON)
        elif t==2:s.ring((0,-1,10),(2.4,1.4),.8,LINEN)
        elif t==3:s.face([(-3,9),(-3,11),(1,13),(3,12),(1,9)],-1,LEAF,2)
        elif t==4:s.box((-2,-1,9),(2,1,10),RUST);studs([(-2,-1,10),(0,-1,12),(2,-1,10)],HONEY)
        elif t==5:s.face([(-3,9),(-3,12),(0,11),(3,13),(3,10),(0,9)],-1,FELT,2)
        elif t==6:
            for x in (-2,0,2):stroke([(x,-1,9,.8),(x+1,-1,12,.8)],LICHEN)
        elif t==7:
            for x,z,w in ((0,10,2.7),(0,11.5,1.9),(0,13,1.1)):s.bead((x,-1,z),(w,1.3,1),STEEL)
        elif t==8:s.box((-2,-1,9),(1,1,13),PEAT);studs([(0,-2,12)],GOLD)
        else:s.ring((0,-1,10),(2,2.2),.85,WOOD);studs([(-2,-1,12),(1,-1,11)],LICHEN)
    if form in (10,12):
        # Fittings are carried only by the garment model. Where worn, empty
        # cuff openings leave the original character's floating hands free.
        if t==0:
            for x in (-4,3):s.face([(x,12),(x+2,12),(x+1,8),(x-1,9)],-1,GLASS,2)
        elif t==1:
            for x in (-4,2):s.box((x,-2,3),(x+2,-1,6),WOOD);studs([(x+1,-2,6)])
        elif t==2:
            for sign in (-1,1):
                for z in (7,9,11):stroke([(sign*2,-1,z,1),(sign*4,-2,z-1,.85)],IVORY)
        elif t==3:s.face([(-4,7),(-3,12),(0,14),(3,12),(1,9),(-1,8)],-1,LICHEN,2)
        elif t==4:s.face([(-4,3),(-4,9),(-2,7),(0,10),(2,6),(4,8),(3,3)],-1,RUST,2)
        elif t==5:
            for x in (-4,-1,2):s.box((x,-2,3),(x+1,-1,6+(x==-1)),FELT)
        elif t==6:
            for j,x in enumerate((-4,-2,0,2,4)):
                stroke([(x,-1,3,.7),(x+(-1)**j,-1,8,.75),(x,-1,12,.68)],LICHEN)
        elif t==7:
            for sign in (-1,1):s.bead((sign*3,-.5,13),(2.3,1.8,2),IVORY)
        elif t==8:s.face([(-4,5),(-5,13),(-2,15),(1,9),(3,6)],-1,LINEN,2)
        else:
            for sign in (-1,1):stroke([(sign*2,-2,12,.75),(sign*4,-2,9,.85),(sign*3,-2,7,.7)],WOOD)
    if form in (7,14):
        if t in (0,3,5,9):
            ornament=(GLASS,LEAF,FELT,LICHEN)[(0,3,5,9).index(t)]
            sites={0:[(-2,4),(0,7),(2,4)],3:[(-2,6),(0,5),(2,7)],5:[(-2,4),(0,4),(2,4)],9:[(-2,7),(0,6),(2,7)]}
            for x,z in sites[t]:s.bead((x,-2.5,z),(1,.9,1),ornament)
        if t==1:s.ring((3,0,6),(2,2.4),.85,BRASS)
        if t==4:s.ring((0,0,7),(3.6,2.5),.85,RUST,True)
        if t==6:stroke([(-2,-2,3,.85),(0,-3,5,.85),(2,-2,8,.85)],LICHEN)
        if t==7:s.bead((0,0,3),(3.6,2.9,2.25),FELT)
        if t==8:stroke([(-3,-2,3,.84),(-1,-3,5,.9),(2,-2,7,.85),(3,0,8,.75)],LINEN)
    return s
