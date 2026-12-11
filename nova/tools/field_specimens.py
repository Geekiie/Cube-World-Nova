"""Cut materials, living socket details and gathered plants from the ten field plates.

Entries follow the stable catalogue index. The selections describe physical
structures, so teeth, reed barbs and coils cut from the same region differ.
"""
from math import cos, pi, sin
from field_voxels import Carving


IVORY=(224,211,169); BONE=(161,136,108); INK=(46,40,50); BRASS=(207,158,75)
HONEY=(223,153,55); LICHEN=(124,143,78); LEAF=(79,119,70); WATER=(117,182,196)
RUST=(153,84,62); GOLD=(228,181,78); GLASS=(178,218,222); FELT=(180,170,150)
COAL=(68,52,53); PURPLE=(152,110,171); PEAT=(105,77,55)

PARTS=(
    "auger flute digger fork split crystals cicada decanter pad geode",
    "spindle scale spring quill hammer bladder wheel bellows tendon bearing",
    "barb scute spur feather tusk roe wing dew hide tooth",
    "burr bark rake leaf living comb seedwing bell hook burl",
    "bill whorl nail thread striker cap membrane syrup fleece gills",
    "nib rib etch vellum ebony honeyfold seal ink fur wickstone",
    "sawbell shell ivory plume antler eggs vane rush down amber",
    "iceauger felt icepick hollow splitpeak crop flight marrow grip knuckle",
    "flint elytron saltclaw pinion spiral seedpod locust pouch sandpaw fulgurite",
    "thorn mosshide chalk moon forkwood fat lace nectar pinepaw endgrain",
)
PARTS=tuple(w for row in PARTS for w in row.split())


def specimen(index, palette):
    t,k=divmod(index,10); kind=PARTS[index]
    s=Carving((17,15,11)); dark,mid,light=palette
    def wand(points,color):s.line(points,color)
    def scar(x,y,z,r=1.35):s.bead((x,y,z),(r,1.5,r),IVORY)
    if kind in ('auger','spindle','iceauger','spiral','whorl','thread'):
        coiled=kind in ('whorl','thread','spiral')
        if coiled:
            path=[]
            for i in range(48):
                a=i/47*2.08*pi; r=1.0+4.2*i/47
                path.append((r*cos(a),-1+i/20,5+r*.75*sin(a),.75 if kind=='thread' else 1.35))
            wand(path,HONEY if kind=='thread' else mid)
            if kind=='whorl':wand([(-2,1,2,2.2),(2,1,1.6,1.9),(5,1,3,1.65)],RUST)
        else:
            wand([(-5,0,1.7,2.35),(4,1,7,1.2),(6,1,9,.65)],IVORY if t==0 else mid)
            path=[]
            for i in range(37):
                u=i/36; a=u*5.5*pi; r=1.75-u*.95
                path.append((-5+10*u,1+cos(a)*r,2+6*u+sin(a)*r,.9))
            wand(path,GLASS if t==7 else BRASS if t==1 else BONE)
    elif kind in ('fork','split','living','antler','splitpeak','forkwood','fulgurite','rake','digger','chalk','saltclaw','spur','icepick','nail','etch'):
        material={'fulgurite':(150,145,122),'living':(135,103,64),'etch':PURPLE,'icepick':GLASS,'saltclaw':IVORY}.get(kind,mid)
        prongs={'fork':2,'split':2,'living':3,'antler':4,'splitpeak':2,'forkwood':3,'fulgurite':3,'rake':4,'digger':3,'chalk':4,'saltclaw':3,'spur':1,'icepick':1,'nail':1,'etch':1}[kind]
        scar(-3,-1,2,2)
        wand([(-3,-1,2,2),(0,0,4,2)],material)
        for j in range(prongs):
            side=(j-(prongs-1)/2)*2.8
            if prongs==1:
                wand([(0,0,4,2),(1,1,7.5,1.8),(4,1,8.5,1.4),(6,1,5,.75)],material)
            else:
                end=8.8-j%2*1.4
                wand([(0,0,4,1.7),(side*.8,j%2,6.0,1.4),(side*1.25,j%2+1,end,1.15),(side*1.36,j%2+1,end+.65,.65)],material)
            if kind in ('fulgurite','fork'):
                s.bead((side*1.25,j%2,end if prongs>1 else 8),(1,1.4,1),INK)
            if kind=='living':s.bead((side*1.32,1,8),(1.45,.8,1),LICHEN)
        if kind=='etch':wand([(0,-1,4,.8),(1,-1,7,.9),(4,-1,8,.65)],IVORY)
    elif kind in ('barb','tusk','ivory','bill','hammer','striker','hook','ebony','rib','thorn','tooth','flint','nib','sawbell'):
        base,face={'ebony':(COAL,(91,73,71)),'tusk':(BONE,IVORY),'ivory':(BONE,IVORY),
                   'flint':(PEAT,(194,153,94)),'nib':(COAL,IVORY),'striker':(RUST,BRASS)}.get(kind,(dark,light))
        if kind in ('ebony','tusk','ivory','hook','rib'):
            wand([(-4,0,2,2.5),(-1,0,3,2.3),(2,1,5,1.8),(4,2,8,1.3),(3,2,9,.75)],base)
            wand([(-4,-1.5,2,1.6),(-2,-1,2.7,1)],face)
            if kind=='rib':wand([(-2,0,3,1.2),(-4,1,6,.85)],BONE)
            if kind=='ivory':
                # Cut ivory is a scrimshawed length with dark etched bands and a
                # squared butt, unlike the raw rooted tusk.
                for x,z in ((-2,3),(1,4.5),(3,7)):s.ring((x,0,z),(.6,2.2),.7,dark)
                s.box((-6,-2,0),(-5,2,4),None);s.box((-5,-2,1),(-5,1,3),BONE)
        elif kind in ('hammer','striker'):
            wand([(-4,0,2,1.6),(-1,0,4,1.8),(2,0,6,2.1)],base)
            s.box((1,-2,5),(5,2,7),face);s.box((4,-2,4),(5,2,8),mid)
        else:
            outline=[(-5,1),(-5,4),(-1,7),(6,9),(3,5),(0,3)]
            s.face(outline,-1,base,3); wand([(-4,-1,3,1.2),(0,-1,6,1),(6,-1,9,.65)],face)
            if kind in ('barb','sawbell','thorn'):
                for x in (-2,1,4):wand([(x,0,4+x*.45,1.1),(x-1,0,2.5+x*.45,.7)],face)
            if kind=='nib':s.box((3,-2,6),(3,3,8),None)
    elif kind in ('flute','scale','scute','shell','elytron','felt','bark','mosshide','hide','fleece','down','fur','grip'):
        soft=kind in ('felt','mosshide','hide','fleece','down','fur','grip')
        s.bead((0,0,3),(6.5,4.6,2.0 if soft else 3.2),mid)
        if soft:
            for j,x in enumerate((-5,-3,-1,1,3,5)):
                wand([(x,2,3.7,1.0),(x+.6,0,4.8,1.1),(x+(j%2),-4.5,3-j%2,.85)],(72,84,92) if kind=='grip' else light if j%3==0 else mid)
            if kind in ('hide','mosshide','down'):
                for side in (-1,1):wand([(side*4,2,3,1.5),(side*7,4,2,1)],LICHEN if kind=='mosshide' else mid)
        elif kind=='flute':
            for x in (-5,-3,0,3,5):wand([(0,4,3,1),(x,0,5.5,.95),(x*1.2,-4,2,.9)],light)
        elif kind=='bark':
            s.bead((0,0,4),(2.2,6,2.2),None)
            wand([(-4,-2,5,1.25),(-3,1,6,1),(-4,3,5,.8)],LICHEN)
        else:
            for y in (-2,1,3):wand([(-5,y,3,.95),(0,y-1,6.3,1),(5,y,3,.95)],dark if kind!='elytron' else GOLD)
            wand([(0,-5,3,1.1),(0,-1,6.8,1.3),(0,3,5,.95)],light)
            if kind=='scale':
                for x in (-4,4):s.bead((x,0,5),(1,1,1),BRASS)
    elif kind in ('cicada','quill','feather','wing','leaf','seedwing','membrane','vellum','seal','plume','vane','hollow','flight','pinion','locust','moon','lace'):
        broad=kind in ('cicada','wing','membrane','vellum','seedwing','seal','locust','lace')
        if broad:
            # An open membrane over two spars, cut from a single paired wing.
            s.face([(-6,1),(-3,5),(2,9),(7,8),(6,5),(1,2)],0,mid,2)
            for x,z in ((-2,4),(1,6),(4,8)):
                wand([(-5,0,2,.9),(x,-1,z,.85),(x+2,0,z-1,.65)],light)
            if kind in ('lace','cicada','locust'):
                for x,z in ((0,4),(3,5),(4,7)):s.bead((x,0,z),(.9,2,1),None)
            if kind=='seal':s.bead((1,-1,4),(2.1,1.15,2),RUST)
        else:
            shape=[(-5,1),(-4,4),(-1,7),(4,10),(5,8),(3,5),(-1,2)]
            s.face(shape,0,mid,2)
            for i in range(4):
                wand([(-4+i*2,0,2+i*1.5,1),(-3+i*2,-.5,3.7+i*1.5,.78)],light if kind!='flight' else dark)
            if kind in ('flight','plume','moon'):
                for i in range(3):s.box((i*2-4,0,3+i*2),(i*2-4,1,3+i*2),None)
        wand([(-6,-.5,1,1.1),(-2,-.5,3,.95),(2,-.5,6,.9),(5,-.5,9,.6)],IVORY if kind in ('flight','hollow','feather') else light)
    elif kind in ('crystals','roe','eggs','crop','comb','honeyfold','fat','seedpod','burr'):
        edible=HONEY if kind in ('comb','honeyfold','fat','eggs') else (204,124,96) if kind=='roe' else light
        s.bead((0,0,2),(5.7,3.6,1.9),FELT if kind=='honeyfold' else mid)
        if kind=='fat':s.bead((0,0,3.5),(5,3.2,1.2),IVORY)
        for j,(x,y,z) in enumerate(((-3,-1,3),(0,1,4),(3,0,3),(-2,2,4),(1,-2,4))):
            s.bead((x,y,z),(1.8,1.6,1.9), (160,58,83) if kind=='crop' else edible)
            if kind in ('comb','honeyfold'):s.bead((x,y,z+1.8),(.85,.85,1.5),dark)
            if kind=='crystals':wand([(x,y,z,1.6),(x,y,z+3,.7)],GLASS)
            if kind=='burr':wand([(x,y,z,.95),(x*1.5,y,z+2,.85),(x*1.5-1,y,z+2,.7)],BONE)
        if kind=='crop' or kind=='seedpod':
            for y in (-2,2):wand([(-5,y,2,1.3),(-1,y,5,1.15),(4,y,3,1.2)],BONE if kind=='crop' else LEAF)
    elif kind in ('wheel','bearing','tendon','spring','geode','knuckle','burl','endgrain','amber','wickstone'):
        if kind in ('burl','endgrain','amber','geode','wickstone','knuckle'):
            s.bead((0,0,3),(5.3,3.4,3),PEAT if kind in ('burl','endgrain') else mid)
        if kind in ('burl','endgrain'):
            for r in (2.1,4.0):s.ring((0,-2,3.5),(r,r*.63),.7,BONE)
            if kind=='burl':s.bead((4,1,4),(2.5,2.2,2.3),LICHEN)
        elif kind=='amber':
            s.face([(-4,2),(-3,7),(1,9),(4,7),(5,3),(1,1)],-1,HONEY,3)
            wand([(-3,-1,3,.7),(-2,-1,6,.8),(0,-1,7,.65)],IVORY)
        elif kind=='wickstone':
            wand([(-1,0,4,1.3),(-1,0,6,1.2),(1,0,7,1),(2,0,9,.7)],COAL)
            s.bead((-2,-2,4),(1,1,.9),IVORY)
        elif kind in ('geode','knuckle'):
            s.bead((1,-2,3.8),(2.7,4.4,2.1),None)
            s.ring((1,-2,3.9),(2.9,2.2),.8,PURPLE if kind=='geode' else light)
        else:
            s.ring((0,0,4.5),(4.4,3.4),1.25,BRASS if kind in ('wheel','bearing') else mid)
            if kind=='wheel':
                for i in range(8):
                    a=i*pi/4;wand([(0,0,4.5,1),(4.5*cos(a),0,4.5+3.5*sin(a),.8),(5.6*cos(a),0,4.5+4.4*sin(a),1)],BRASS)
            elif kind=='spring':s.ring((1,2,4),(3.6,3.4),.9,light,start=.5,end=5.6)
            elif kind=='tendon':
                for z in (5,7):wand([(3,0,5,.85),(5,1,z,1),(7,0,z+1,.65)],BONE)
    elif kind in ('pad','pinepaw','sandpaw'):
        s.bead((0,0,3),(3.7,3.6,2.3),dark)
        for j,(x,y) in enumerate(((-4,2),(-1.6,4),(1.6,4),(4,2))):
            s.bead((x,y,3.8),(1.65,1.7,1.4),light if kind=='pad' else mid)
    elif kind in ('cap','gills','bell','nectar','marrow'):
        if kind=='marrow':
            wand([(-4,0,1.5,2.1),(-1,0,4,1.6),(3,1,7,2.35)],IVORY)
            wand([(-3,-1,2,1),(0,-1,4.7,1),(3,0,7.8,1.5)],WATER)
        else:
            s.bead((0,0,5),(5.5,3.6,3.2),mid)
            if kind in ('bell','nectar'):s.bead((0,0,3),(3.7,3,2.3),None)
            for x in (-3,0,3):
                if kind=='cap':s.bead((x,-2,6),(1.05,1.7,1.3),dark)
                elif kind=='gills':wand([(0,1,6,1),(x*1.5,-2,4,.85)],IVORY)
                else:wand([(x,0,5,1.4),(x*1.3,0,2,1.1)],PURPLE)
            if kind in ('bell','nectar'):s.bead((0,0,1),(1.5,1.3,1.4),HONEY)
    else:
        # Separately closed sacs: the neck, bindings, coarse rind and carried
        # oil distinguish these materials when picked up beneath the feet.
        fluid={'decanter':(74,100,105),'bladder':HONEY,'bellows':RUST,'dew':WATER,
               'syrup':HONEY,'ink':(69,51,93),'rush':LICHEN,'pouch':FELT}[kind]
        s.bead((-1,0,3.5),(4.6,3.6,3.3),fluid)
        wand([(1,0,5,1.9),(3,0,7,1.45),(3,0,9,1.3)],dark)
        s.ring((3,0,7),(1.5,1.4),.75,BONE,horizontal=True)
        if kind in ('bladder','pouch','bellows'):
            for x in (-3,0):wand([(x,-3,2,.8),(x,-3,5,.8),(x,0,6.5,.8)],PEAT)
        if kind in ('dew','decanter','syrup'):wand([(-3,-2,3,.7),(-3,-2,5,.8)],GLASS)
    return s


def botanical(t,palette):
    s=Carving((13,11,13)); _,mid,tip=palette
    blooms=(WATER,BRASS,IVORY,(214,124,114),RUST,PURPLE,(212,177,183),(108,153,194),(199,120,94),IVORY)
    if t in (1,4):
        for x,y,h,w in ((-2,0,5,2.8),(1,1,8,3),(3,-1,4,2)):
            s.line([(x,y,0,1.0),(x,y,h-1,1)],BONE if t==4 else LEAF)
            s.bead((x,y,h),(w,w*.74,w*(1.15 if t==4 else .38)),blooms[t])
            for i in (-1,1):s.bead((x+i,y-1,h+.4),(.75,1,.85),mid)
        return s
    shoots=1 if t in (0,3,8) else 3
    for j in range(shoots):
        side=j-1 if shoots==3 else 0; x=side*3; h=11-abs(side)*2
        s.line([(0,0,0,1.0),(side,0,4,1),(x,side,h,.78)],LEAF)
        for z in (3,5,7):
            for hand in (-1,1):
                end=x*.6+hand*(2.4 if t in (0,3,6) else 1.65)
                s.line([(x*.6,side*.5,z,.75),(end,side*.5,z+1,1.15 if t==8 else .8)],mid)
        if t==2:s.bead((x,side,h-1),(1.35,1.15,2),IVORY)
        elif t in (5,6,7,9):
            for i in range(5):
                a=i*2*pi/5;s.bead((x+1.3*cos(a),side+1.3*sin(a),h),(.95,.95,1.0),blooms[t])
            s.bead((x,side,h+1),(.9,.9,.75),IVORY if t!=9 else HONEY)
        else:s.bead((x,side,h),(.95,1,1.45),blooms[t])
    return s
