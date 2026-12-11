"""Socket-sized anatomical studies for species that share both a rig and a field attack.

The scale is a 17 × 15 × 12 voxel head or back socket. A branch is a sequence
of (x, y, z, radius) sections, from its attachment to its tip. The central
column is x=0 and the animal faces +y. The cut specimen uses the same study.
"""
import math


def anatomy(index, palette):
    voxels = {}
    dark, mid, light = palette

    def draw(bounds, inside, color):
        (x0,x1),(y0,y1),(z0,z1)=bounds
        for x in range(max(-8, math.floor(x0)), min(8, math.ceil(x1))+1):
            for y in range(max(-7, math.floor(y0)), min(7, math.ceil(y1))+1):
                for z in range(max(0, math.floor(z0)), min(11, math.ceil(z1))+1):
                    if inside(x,y,z):
                        voxels[x,y,z]=color

    def lobe(center,radii,color):
        a,b,c=center
        rx,ry,rz=radii
        draw(((a-rx,a+rx),(b-ry,b+ry),(c-rz,c+rz)),
             lambda x,y,z: ((x-a)/rx)**2+((y-b)/ry)**2+((z-c)/rz)**2<=1,color)

    def stalk(*path, color=mid):
        for start,end in zip(path,path[1:]):
            a,b,c,r=start
            e,f,g,s=end
            dx,dy,dz=e-a,f-b,g-c
            length=dx*dx+dy*dy+dz*dz
            reach=max(r,s)
            def inside(x,y,z):
                t=max(0,min(1,((x-a)*dx+(y-b)*dy+(z-c)*dz)/length))
                return (x-a-t*dx)**2+(y-b-t*dy)**2+(z-c-t*dz)**2<=(r+t*(s-r))**2
            draw(tuple((min(p,q)-reach,max(p,q)+reach) for p,q in zip(start[:3],end[:3])),inside,color)

    def pair(*path,color=mid):
        for sign in (-1,1):
            stalk(*[(sign*x,y,z,r) for x,y,z,r in path],color=color)

    if index==1:  # Fluted limpet. The growth rings cross a flat, low foot.
        lobe((0,0,1),(7.8,6.7,1.8),dark)
        for y in (-4,-1,2,5):
            pair((0,y-1,5,1.5),(3,y,3,1.1),(6,y+1,2,.8),color=light if y==-1 else mid)
        lobe((0,0,5),(2.4,2.2,1.6),light)
    elif index==21:  # Canal terrapin. A central keel joins three overlapping gate scutes.
        for y,z,width in ((-3,2,5.6),(0,3,6.5),(3,3,5.1)):
            lobe((0,y,z),(width,2.6,2.2),mid)
            pair((0,y,5,1.1),(3,y-1,4,1),(width-1,y-1,3,.6),color=dark)
        stalk((0,-5,2,1.4),(0,-1,8,1.3),(0,4,6,.8),(0,6,3,.6),color=light)
    elif index==41:  # Fired whorl. The spiral is deliberately side-on like a snail shell.
        lobe((0,-1,3),(4.2,5,3.7),dark)
        stalk((0,4,2,2.1),(0,3,6,2.2),(0,0,9,2.2),(0,-4,8,2),(0,-5,5,1.8),
              (0,-3,3,1.6),(0,0,4,1.3),(0,0,6,.9),color=mid)
        for side in (-1,1):
            stalk((side*2,3,2,1),(side*2,2,6,1),(side*2,-1,8,1),
                  (side*2,-3,7,1),(side*2,-3,5,.8),(side*2,-1,5,.6),color=light)
    elif index==61:  # Bog bell. Four scalloped corners hang below a high shell crown.
        lobe((0,0,3),(5.4,4.6,3.6),dark)
        for y in (-3,3):
            pair((1,y,5,1.7),(4,y,4,2),(6,y,1,1.6),color=mid)
        lobe((0,0,6),(3.9,3.6,2.8),mid)
        stalk((0,-2,6,1.3),(0,-1,9,1),(0,1,9,1),(0,2,6,1.3),color=light)
    elif index==2:  # Quarry mole. A heavy three-toed shovel rather than an array of spikes.
        lobe((0,-1,2),(5.6,3.9,2.2),mid)
        for x in (-4,0,4):
            stalk((x,-1,2,1.9),(x,2,4,1.6),(x,5,3,1.2),(x,7,1,.6),color=light)
    elif index==22:  # Mud fin, with narrow rays under a triangular sail.
        lobe((0,0,1),(2.3,5.4,1.5),dark)
        for y,height in ((-4,3),(-2,6),(0,9),(2,7),(4,4)):
            stalk((0,y,1,1.4),(0,y-1,height,1.3),(0,y-2,height+.5,.65),color=mid)
        stalk((0,3,1,1.6),(0,0,7,1.4),(0,-2,10,.7),color=light)
    elif index==32:  # Loam rake. A fork of root and four outward-curled fingers.
        stalk((0,-4,0,2.3),(0,-1,3,2),(0,2,3,1.6),color=dark)
        pair((1,0,2,1.8),(3,1,4,1.5),(5,5,3,1.1),(7,5,2,.6))
        pair((1,1,3,1.3),(2,4,4,1.1),(2,6,2,.7),color=light)
    elif index==42:  # Clinker slag nail. A broad broken knuckle supports one fouled, heavy pick.
        lobe((-1,-1,2),(4.4,3.3,2.7),dark)
        lobe((2,0,3),(2.8,3.3,2.6),mid)
        stalk((-1,-2,2,2.4),(-1,0,5,2.3),(-1,3,8,1.8),(-1,6,7,.9),color=light)
        stalk((3,-2,2,1.4),(4,0,4,1.2),(4,2,5,.7),color=mid)
    elif index==52:  # Engraved claw. A crescent with two inlaid ribs over the root.
        stalk((-4,-2,1,2.3),(-3,-1,4,2.3),(0,0,7,2.1),(3,1,8,1.7),
              (6,2,7,1.2),(7,3,5,.6),color=mid)
        for y in (-2,1):
            stalk((-4,y,2,1.1),(-2,y,5,.8),(1,y,7,.65),color=light)
    elif index==82:  # Saltpan vole. Broad salt spades flank a low crystalline ridge.
        pair((1,-2,2,2),(3,0,3,1.9),(5,3,3,1.4),(6,5,2,1))
        for x,y,z,r in ((-4,0,4,1.8),(-2,-1,6,1.5),(1,0,5,1.8),(4,2,4,1.2)):
            stalk((x,y,1,r),(x,y,z,r*.72),color=light)
    elif index==5:  # Crystal roe in a single shallow cup. Each egg has a cleaved peak.
        lobe((0,0,2),(5.9,4.8,2.4),dark)
        for x,y,z in ((-3,-1,4),(1,-2,5),(3,1,4),(-1,2,4)):
            lobe((x,y,z),(2,1.8,2.1),mid)
            stalk((x,y,z,1.5),(x,y,z+2.4,.6),color=light)
    elif index==25:  # Silverbank cray. Small round roe under two successive tail fans.
        for y in (-3,1):
            pair((1,y,2,1.8),(3,y,4,1.9),(6,y+1,3,2.2))
            pair((2,y+1,3,.9),(6,y+2,3,.7),color=light)
        for x in (-3,0,3):
            lobe((x,4,1.5),(1.6,1.5,1.5),light)
    elif index==65:  # Rushwater cray. Long bare swimmerets suspend two narrow egg strings.
        for x in (-3,3):
            stalk((x,-5,1,1.1),(x,-2,4,1.4),(x,4,4,1.2),(x,6,2,.8),color=dark)
            for y in (-2,1,4): lobe((x,y,3),(1.9,1.4,2),light if y==1 else mid)
    elif index==7:  # Lamprey sucker. Leave a clear central mouth surrounded by denticles.
        ring=[(4.5*math.cos(a*math.pi/4),2,3.6+3.2*math.sin(a*math.pi/4),1.35) for a in range(8)]
        stalk(*ring,ring[0],color=mid)
        for a in range(8):
            x,y,z,r=ring[a]
            stalk((x,y,z,.9),(x*.7,3.7,3.6+(z-3.6)*.7,.6),color=light)
        pair((3,-4,1,1.5),(4,1,3,1.8),color=dark)
    elif index==17:  # Pressure sac. A little stopcock rises between a pair of bellows.
        for x in (-3,3): lobe((x,0,2.8),(2.8,4.7,2.7),mid)
        stalk((0,0,2,1.7),(0,0,6,1.3),(0,3,7,1.1),color=dark)
        stalk((-2,2,7,1.1),(2,2,7,1.1),color=light)
        for y in (-2,1): pair((1,y,4,1),(4,y,4,1),(5,y,2,.75),color=light)
    elif index==27:  # Cistern newt. An asymmetrical teardrop under three wet dorsal gills.
        lobe((-1,-1,2),(3.4,4.8,2.5),mid)
        for y,h in ((-3,5),(0,8),(3,6)):
            stalk((1,y,1,1.5),(3,y,4,1.45),(4,y-1,h,1),(5,y-2,h,.55),color=light)
    elif index==43:  # Fruitbat. Amber filaments hang from the rim of each leaf-shaped ear.
        pair((2,0,1,1.6),(3,0,5,1.8),(5,0,8,1.4),(6,-1,9,.65))
        pair((4,0,7,1),(6,1,5,.8),(6,2,3,1.4),color=light)
    elif index==53:  # The belfry bat has tall, folded vellum ears with an open inset.
        pair((2,0,1,1.7),(3,-1,5,1.5),(3,-2,10,.85))
        pair((3,-2,9,.8),(5,-1,7,1.1),(6,0,4,1.3),(2,1,2,1.2),color=light)
        stalk((0,2,1,1.3),(0,3,4,1.2),(0,4,5,.6),color=dark)
    elif index==44:  # Chimney ram, curled kiln horns with a blunt strikers' face.
        pair((2,0,2,2),(4,-1,5,1.9),(6,-2,6,1.7),(7,-3,4,1.6),(7,-2,2,1.5),(6,0,2,1.45))
        pair((6,0,2,1.5),(5,2,3,1.35),color=light)
    elif index==55:  # Two folded parchment wing covers, with stitched spines.
        ink=(85,64,76)
        vellum=(209,185,142)
        worn=(175,145,110)
        edge=(234,214,168)
        clasp=(157,117,75)
        for y in range(-6,7):
            width=6 if -3<=y<=3 else 5 if -5<=y<=5 else 3
            for x in range(-width,width+1):
                crest=abs(x)
                surface=7-min(3,crest//2)-(1 if abs(y)>4 else 0)
                if crest==0:
                    voxels[x,y,surface-1]=ink
                    continue
                for z in range(surface-2,surface+1):
                    face=ink if z==surface-2 else worn if z<surface else vellum
                    if z==surface:
                        if crest==width or y==-6:face=edge
                        elif (y in (-3,1,4) and 2<=crest<=width-2):face=ink
                        elif crest==1:face=clasp
                    voxels[x,y,z]=face
        for y in (-3,3):
            for x in (-1,0,1):voxels[x,y,7]=clasp
    elif index==54:  # Obituary auroch, broad swept ebony crescents that lift at the ends.
        pair((1,1,2,2.1),(3,1,3,1.9),(6,0,4,1.6),(7,-2,6,1.3),(7,-4,8,.85))
        pair((7,-4,8,.85),(6,-5,10,.55),color=light)
    elif index==62:  # Fen nibbler's compact ivory incisors arch forward through the reeds.
        lobe((0,0,1),(3.8,2.6,1.9),dark)
        pair((1.6,0,2,1.35),(2,2,4,1.35),(2,4,4,1.1),(1.5,6,2,.7),color=light)
    elif index==72:  # Cornice pika. An ice-axe claw has a tall adze and a narrow hooked point.
        stalk((0,-1,1,2),(0,-1,5,1.7),(0,0,8,1.3),color=dark)
        stalk((0,-4,7,1.55),(0,0,8,1.6),(0,3,7,1.2),(0,5,5,.85),(0,5,4,.5),color=light)
    elif index==92:  # Barrow pika. Flat chalk toes spread from a rounded shovel.
        lobe((0,-2,1.5),(4.4,3.6,2),mid)
        for x in (-4,-2,1,4):
            stalk((x*.55,-1,2,1.3),(x,2,3,1.3),(x*1.3,5,2.5,.9),color=light)
    elif index==64:  # Marshlight hart. Wide palmate bog antlers carry a cluster of luminous tines.
        pair((1,0,2,1.65),(3,0,4,1.5),(5,0,5,1.5),(7,-2,7,.8))
        for x,z in ((3,7),(5,9),(6,8)):
            pair((x,0,4.5,1),(x,1,z,.8),color=light)
    elif index==74:  # Alpine ibex. Long horns sweep back, with exposed ribs on each bend.
        pair((2,2,1,1.9),(3,1,4,1.7),(4,-1,7,1.5),(4,-4,9,1.25),(3,-6,10,.75))
        for x,y,z in ((2.5,1.5,3),(3.5,0,5.5),(4,-2,7.7)):
            pair((x-.7,y,z,.9),(x+.8,y+.3,z+.3,.85),color=light)
    elif index==60:  # Rushbill reedhen. A flat beak with a saw-edged upper lamina.
        lobe((0,1,2),(4,5.7,1.65),mid)
        stalk((0,-2,3,1.2),(0,1,3.7,1),(0,6,2.5,.65),color=light)
        for y in (0,2,4):pair((2.7,y,2.5,.9),(3.8,y+.5,1.1,.7),color=dark)
    elif index==80:  # Dune borer. One flint wedge and two shorter cutting edges.
        lobe((0,-1,1),(4,3,1.8),dark)
        stalk((0,0,1,2),(0,1,4,2.3),(0,3,7,1.5),(0,4,10,.55),color=light)
        pair((2,0,1,1.4),(3,1,3,1.4),(4,3,4,.75))
    return voxels
