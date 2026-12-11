"""Carve the six plants named in the town guild's underground remedy commissions."""
from asset_paths import runtime_path
from grove_models import Cub

MOSS = (70, 96, 70)
LEAF = (94, 127, 78)
VEIN = (135, 161, 95)

def stalk(model, points, color):
    for start, end in zip(points, points[1:]):
        steps = max(abs(a-b) for a,b in zip(start,end))
        for i in range(steps+1):
            x,y,z = (round(a+(b-a)*i/max(1,steps)) for a,b in zip(start,end))
            model.box(x,y,z,1,1,1,color)

def spray(model, x, y, z, tone, vein):
    model.box(x,y,z,3,2,1,tone)
    model.box(x+1,y+1,z+1,2,2,1,vein)

def flower(model, x, y, z, petals, light, heart):
    model.box(x-1,y-2,z,2,2,1,petals)
    model.box(x+1,y-1,z,2,2,1,light)
    model.box(x-2,y,z,2,2,1,petals)
    model.box(x,y+1,z,2,2,1,light)
    model.box(x,y,z+1,1,1,1,heart)

def violet():
    plant=Cub(12,10,12)
    stalk(plant,[(5,4,0),(5,4,4),(6,4,6),(7,4,7)],MOSS)
    stalk(plant,[(5,4,2),(4,4,4),(3,5,5)],LEAF)
    spray(plant,2,3,2,LEAF,VEIN)
    spray(plant,6,5,2,MOSS,LEAF)
    flower(plant,7,4,8,(129,90,153),(174,128,188),(222,183,102))
    plant.box(8,2,8,1,1,2,(151,109,175))
    return plant

def flax():
    plant=Cub(11,9,15)
    for i,(x,y,top) in enumerate(((2,3,10),(5,5,13),(8,3,11))):
        stalk(plant,[(5,4,0),(4+i,4,4),(x,y,top)],(112,129,81))
        plant.box(x,y,top-1,1,1,3,(177,151,89))
        plant.box(x-1,y,top-1,1,1,1,(215,186,114))
        plant.box(x+1,y,top,1,1,1,(205,172,97))
    stalk(plant,[(5,4,1),(7,5,4),(9,5,6)],LEAF)
    return plant

def cress():
    plant=Cub(13,11,8)
    stems=[((2,4,3),(1,3,3)),((5,8,4),(5,7,4)),((9,6,4),(8,5,4)),((6,2,5),(6,1,5))]
    for point,leaf in stems:
        stalk(plant,[(5,5,0),(5,5,2),point],(80,113,93))
        spray(plant,*leaf,(85,144,116),(139,177,133))
    plant.box(5,4,0,2,2,1,(145,137,99))
    return plant

def feverfew():
    plant=Cub(14,11,14)
    for x,y,top in ((4,4,9),(9,6,11),(7,3,8)):
        stalk(plant,[(6,5,0),(6,5,5),(x,y,top)],LEAF)
        flower(plant,x,y,top,(198,198,159),(229,221,183),(198,153,63))
    spray(plant,3,5,3,MOSS,LEAF)
    spray(plant,7,5,4,LEAF,VEIN)
    return plant

def clove():
    plant=Cub(12,10,12)
    for x,y,top in ((7,4,9),(3,5,7),(8,6,6)):
        stalk(plant,[(5,4,0),(5,4,4),(x,y,top-2)],(112,100,67))
        plant.box(x-1,y,top-2,2,2,3,(151,67,52))
        plant.box(x,y,top,2,2,1,(201,94,62))
        plant.box(x,y,top+1,1,1,1,(220,130,71))
    spray(plant,2,3,3,(94,111,67),(137,141,75))
    return plant

def balm():
    plant=Cub(12,10,11)
    stalk(plant,[(5,4,0),(6,5,4),(6,5,9)],(75,92,82))
    for x,y,z,dx in ((4,4,3,-1),(7,5,5,1),(5,5,7,-1)):
        for i in range(4):
            width=2 if i in (1,2) else 1
            plant.box(x+dx*i,y,z+i//2,1,width,1,(149,162,148))
            plant.box(x+dx*i,y+1,z+i//2,1,width,1,(85,117,105))
    return plant

PLANTS=(("vein-violet",violet),("tomb-flax",flax),("moonwater-cress",cress),
        ("deep-feverfew",feverfew),("ember-clove",clove),("night-balm",balm))

def carve(folder):
    # 2.2.4: finished like Alpha's own herbs (flat saturated tones stepped per
    # height layer, cropped to the plant) by fieldcraft_models.alpha_cub.
    from fieldcraft_models import alpha_cub
    for name,sculpt in PLANTS:
        plant=sculpt()
        def paint(x,y,z,plant=plant):
            i=3*(round(x+(plant.w-1)/2)+plant.w*(round(y+(plant.d-1)/2)+plant.d*z))
            rgb=tuple(plant.pixels[i:i+3])
            return rgb if any(rgb) else None
        alpha_cub("z"*62+"-"+name+".cub",(plant.w,plant.d,plant.h),paint,folder)

if __name__=="__main__":
    carve(runtime_path("zz-nova-fieldcraft")/"models")
