"""Voxel sculpture for the recessed pilot, the treant's bridle and the wall-wraith."""
from grove_models import Cub


def cockpit():
    hull=(96,105,90);rim=(133,141,121);shadow=(49,59,53);rail=(114,105,79)
    m=Cub(20,19,17)
    # A real flight well with an open front and four stepped armour panels.
    m.cross_section(2,2,0,16,14,4,hull)
    m.cross_section(2,2,4,16,12,2,shadow)
    for x in (1,15):
        m.cross_section(x,3,4,4,12,7,hull)
        m.box(x+1,3,11,2,9,2,rim)
        m.box(x+1,13,5,2,3,3,rim)
    m.cross_section(2,1,5,16,5,8,hull)
    m.cross_section(3,2,13,14,5,2,rim)
    for x in (4,9,14):m.box(x,1,7,1,1,4,shadow)
    m.box(5,14,4,10,2,2,hull);m.box(5,15,6,10,1,1,rim)
    # Shoulders and seat sit back from the front rail; they read through
    # either side's stepped cutout. Distinct eyes and collar survive the turn.
    m.cross_section(7,6,5,6,5,3,rail)
    m.box(7,7,8,6,4,4,(48,102,96))
    m.cross_section(7,8,12,6,5,3,(199,155,99))
    m.box(8,12,13,1,1,1,(64,64,51));m.box(11,12,13,1,1,1,(64,64,51))
    m.cross_section(6,6,15,8,7,1,(69,101,87))
    m.box(8,7,16,5,4,1,(95,128,108))
    for x in (5,13):
        m.box(x,11,8,2,3,2,(196,151,99));m.box(x,12,7,1,3,1,rail)
        m.box(x,13,8,1,1,1,(222,181,122))
    return m


def bridle(crown):
    # Two independent loops pass around the fork and meet the rider's
    # detached gloves. The back shows a roll and the saddle's brass fastening.
    for x in (10,18):
        for y,z in ((15,9),(16,8),(16,7),(15,6),(14,5),(13,5)):
            crown.box(x,y,z,1,1,1,(109,79,49))
        crown.box(x,14,10,1,2,1,(231,184,120))
    crown.box(11,6,10,8,2,3,(97,67,49))
    for x in (12,17):
        crown.box(x,6,10,1,2,3,(155,126,70))
    crown.box(15,7,14,3,2,2,(143,102,58))
    return crown


def shade():
    ivory=(158,165,144);rim=(181,186,162);side=(125,140,123)
    hollow=(44,58,48);eye=(106,207,126);core=(157,232,153)
    skull=Cub(23,18,21)
    for z in range(1,21):
        inset=3 if z==20 else 2 if z>=18 else 1 if z<4 or z>=15 else 0
        end=16 if z<8 else 17
        skull.cross_section(inset,1+inset//2,z,23-inset*2,end-inset,1,
                            rim if z>17 else ivory if z>=5 else side)
    # Carve both wells into the solid front before seating the eyes inside.
    for x in (3,13):
        skull.box(x,14,5,7,4,6,(0,0,0))
        skull.box(x,13,5,7,1,6,hollow)
        skull.box(x+2,14,7,3,1,3,eye);skull.box(x+3,15,8,1,1,2,core)
        skull.box(x,14,11,7,3,1,rim)
    skull.box(10,16,4,3,2,5,rim)
    skull.box(11,16,3,2,1,2,hollow)
    for x,z in ((1,11),(2,13),(20,9),(19,4)):
        skull.box(x,4,z,2,6,1,side)
    for x in (3,17):
        skull.box(x,2,10,2,4,3,(143,152,130))
    jaw=Cub(21,15,13)
    jaw.cross_section(1,2,10,19,12,3,side)
    jaw.box(3,12,10,15,2,2,ivory)
    for x,bottom in ((1,4),(4,0),(7,3),(10,1),(13,5),(16,2),(18,0)):
        jaw.box(x,10+(x%2),bottom,2,3,11-bottom,ivory if x%2 else side)
        jaw.box(x,12+(x%2),bottom+1,1,1,4,rim)
    jaw.cross_section(3,1,8,15,6,3,side)
    wisdom=Cub(12,9,10)
    for x,y,z in ((1,3,1),(3,5,4),(7,2,0),(9,4,2)):
        wisdom.box(x,y,z,2,3,9-z,side)
        wisdom.box(x,y,z,1,2,1,ivory)
    wisdom.cross_section(0,2,8,12,7,2,ivory)
    return dict(hood=skull,shroud=jaw,sleeve=wisdom)
