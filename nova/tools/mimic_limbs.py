"""Carve the six masked faces and jointed striking limbs of the wandering mimics."""
from pathlib import Path
import argparse
from asset_paths import runtime_path
from grove_models import Cub

PREFIX = "z" * 36 + "-maw-"
DARK = (52, 47, 41)
IVORY = (215, 199, 153)
FLAX = (181, 158, 112)
HEM = (123, 110, 81)
WOOD = (115, 79, 48)
GRAIN = (159, 114, 67)
STONE = (103, 111, 108)
LIGHT = (145, 148, 128)
LICHEN = (107, 135, 96)
BRASS = (186, 140, 68)
IRON = (83, 86, 79)
PLUM = (118, 75, 74)
EYES = (205, 197, 130)


def canvas_face():
    m = Cub(18, 15, 14)
    for z in range(6):
        m.cross_section(2, 3, z, 14, 9, 1, HEM if z < 2 else FLAX)
    m.cross_section(3, 4, 6, 12, 9, 3, DARK)
    for z in range(6):
        m.cross_section(1+z, 2+z//2, 8+z, 16-2*z, 12-z//2, 1, HEM if z==4 else FLAX)
    for x in (3, 6, 10, 13):
        m.box(x, 12, 6, 2, 1, 2 if x in (3, 13) else 1, IVORY)
    for x in (4, 12):
        m.box(x, 12, 9, 2, 1, 1, (159, 194, 154))
    m.box(8, 12, 1, 2, 3, 2, (135, 87, 74))
    return m


def keystone_face():
    m = Cub(19, 13, 16)
    m.cross_section(1, 2, 2, 17, 10, 8, STONE)
    m.cross_section(0, 1, 10, 19, 11, 4, LIGHT)
    for x in (1, 14):
        m.box(x, 8, 4, 4, 5, 5, STONE)
        m.box(x+1, 11, 8, 3, 1, 1, (166, 189, 156))
    m.box(4, 11, 5, 11, 1, 3, DARK)
    for x in (5, 8, 11):
        m.box(x, 12, 5, 2, 1, 2, LIGHT)
    m.box(8, 10, 8, 4, 3, 6, (159, 148, 109))
    m.box(10, 12, 11, 1, 1, 3, STONE)
    m.box(3, 3, 14, 5, 5, 2, LICHEN)
    return m


def pollard_face():
    m = Cub(19, 14, 19)
    m.cross_section(4, 3, 1, 11, 8, 12, WOOD)
    m.cross_section(2, 2, 9, 15, 11, 5, GRAIN)
    m.box(5, 11, 6, 9, 2, 4, DARK)
    for x in (4, 12):
        m.box(x, 12, 10, 3, 2, 2, DARK)
        m.box(x+1, 13, 11, 2, 1, 1, (192, 201, 112))
    for x, step in ((3,-1),(13,1)):
        for i in range(3):
            m.box(x+step*i, 4+i, 12+i, 3, 3, 4, WOOD)
        m.cross_section(max(0,x+step*2-1), 4, 16, 5, 5, 2, LICHEN)
    m.box(8, 2, 13, 4, 4, 6, WOOD)
    m.box(8, 2, 18, 4, 4, 1, (187, 149, 87))
    return m


def toll_mask():
    m = Cub(17, 13, 16)
    m.cross_section(2, 2, 1, 13, 10, 10, (126, 93, 68))
    m.cross_section(2, 2, 10, 13, 9, 4, PLUM)
    m.cross_section(0, 1, 10, 17, 12, 2, (150, 109, 78))
    m.box(4, 4, 14, 8, 5, 2, PLUM)
    m.box(4, 11, 7, 9, 2, 2, DARK)
    m.box(5, 12, 8, 2, 1, 1, EYES)
    m.box(11, 12, 7, 3, 1, 3, BRASS)
    m.box(12, 12, 4, 1, 1, 3, (144, 117, 82))
    m.box(8, 11, 4, 2, 2, 3, GRAIN)
    m.box(5, 10, 1, 6, 2, 2, (101, 77, 60))
    return m


def shutter_face():
    m = Cub(19, 14, 16)
    m.cross_section(2, 2, 1, 15, 10, 10, (175, 151, 107))
    m.box(2, 11, 3, 15, 1, 7, WOOD)
    for x in (3,12):
        m.box(x, 12, 7, 4, 1, 3, DARK)
        m.box(x+1, 12, 7, 2, 2, 1, (226, 171, 83))
        m.box(x, 12, 3, 3, 2, 3, (104, 116, 95))
    m.box(7, 12, 3, 5, 2, 2, DARK)
    for z in range(4):
        m.cross_section(z, 1+z, 11+z, 19-2*z, 12-2*z, 1, LIGHT if z==2 else STONE)
    m.box(13, 4, 13, 3, 3, 3, WOOD)
    return m


def gilt_lid():
    m = Cub(19, 14, 12)
    m.cross_section(1, 2, 1, 17, 11, 3, WOOD)
    m.cross_section(2, 3, 4, 15, 9, 2, DARK)
    m.cross_section(0, 1, 6, 19, 12, 3, GRAIN)
    m.cross_section(2, 3, 9, 15, 8, 3, WOOD)
    for x in (3,14):
        m.box(x, 2, 8, 2, 10, 2, BRASS)
        m.box(x, 11, 7, 2, 2, 1, IVORY)
    for x in (3,6,10,14):
        m.box(x, 12, 5, 2, 1, 2, IVORY)
    m.box(8, 11, 7, 4, 3, 3, BRASS)
    m.box(10, 13, 8, 1, 1, 1, DARK)
    return m


def limb(kind, foot):
    m = Cub(11, 13, 10)
    # All parts keep the old eleven-by-thirteen joint canvas. The ankle is
    # at the rear and the striking or planted side faces positive Y.
    if kind=="canvas":
        if foot:
            # Snowshoe of rolled canvas, rear binding and split anchor pegs.
            m.cross_section(1,1,1,9,10,2,HEM)
            m.box(3,2,3,5,4,4,FLAX)
            m.box(2,4,5,7,2,2,HEM)
            for x,y in ((1,6),(7,7)):
                m.box(x,y,1,2,5,2,WOOD);m.box(x,y+4,0,2,1,3,GRAIN)
            m.box(4,2,7,3,2,2,HEM)
        else:
            # Two tent stakes in a folded canvas sling. The downward hooks
            # and the daylight between them stay visible from the front.
            m.cross_section(2,1,4,7,5,4,FLAX)
            m.box(1,3,6,9,2,2,HEM)
            for x,y in ((1,5),(7,6)):
                m.box(x,y,4,2,6,2,GRAIN);m.box(x,y+4,1,2,2,4,IRON)
            m.box(4,1,7,3,3,2,WOOD)
    elif kind=="lintel":
        if foot:
            # An arch pier settles on two separated pads of broken plinth.
            m.cross_section(3,1,3,5,6,5,STONE)
            m.box(2,2,7,6,3,2,LIGHT)
            m.box(1,4,2,9,4,2,STONE)
            m.box(0,4,0,4,7,3,LIGHT);m.box(6,6,0,4,6,3,STONE)
            m.box(7,8,3,2,2,1,LICHEN)
        else:
            # Forked voussoirs open round the target instead of a solid fist.
            m.cross_section(2,1,5,7,5,4,STONE)
            m.box(1,4,4,3,5,3,LIGHT);m.box(7,4,3,3,5,3,STONE)
            m.box(0,7,2,3,4,4,STONE);m.box(8,7,2,3,5,3,LIGHT)
            m.box(1,9,1,2,3,2,LICHEN)
    elif kind=="pollard":
        if foot:
            # A buttressed ankle divides into three lobed, ground-bearing roots.
            m.cross_section(3,2,2,5,5,6,WOOD)
            m.box(4,2,7,3,3,2,GRAIN)
            for x,y,end in ((1,4,10),(4,6,13),(7,4,9)):
                m.box(x,y,1,3,end-y,2,WOOD);m.box(x,end-2,0,2,2,2,GRAIN)
            m.box(1,3,3,3,3,2,LICHEN)
        else:
            # A split pollard hook rises on one side; one shorter snapped
            # twig exposes pale end-grain behind the farther claw.
            m.cross_section(3,1,3,5,6,5,WOOD)
            m.box(1,3,4,4,5,3,GRAIN);m.box(1,6,5,2,4,3,WOOD)
            m.box(0,8,7,3,3,2,GRAIN)
            m.box(6,5,3,3,6,2,WOOD);m.box(7,9,2,3,3,2,GRAIN)
            m.box(4,1,7,2,2,2,LICHEN)
    elif kind=="peddler":
        if foot:
            # A narrow high-heeled road boot with a small, angled buckle.
            m.box(3,1,0,4,3,2,WOOD);m.box(3,2,2,5,5,6,PLUM)
            m.cross_section(2,4,1,7,8,3,WOOD)
            m.box(3,9,3,5,3,1,GRAIN);m.box(6,4,5,3,2,2,BRASS)
            m.box(3,1,7,5,3,2,PLUM)
        else:
            # A suspended balance hook and brass weights on a bent shop scale.
            m.box(3,1,4,4,4,5,PLUM);m.box(2,4,5,6,3,2,BRASS)
            m.box(1,6,6,9,2,2,WOOD)
            m.box(1,7,3,1,3,4,IRON);m.box(0,8,2,3,4,1,BRASS)
            m.box(8,7,2,1,3,5,IRON);m.box(7,8,1,4,4,2,BRASS)
    elif kind=="croft":
        if foot:
            # A sawn foundation stump sits on two offset stone corbels.
            m.cross_section(3,1,4,5,6,5,WOOD)
            m.box(2,3,3,7,4,2,GRAIN)
            m.cross_section(0,3,0,6,8,3,STONE);m.cross_section(6,6,0,5,6,3,LIGHT)
            m.box(4,4,5,1,3,1,IRON)
        else:
            # The extended shutter is a real slatted fist, with alternating
            # gaps and a diagonal wooden brace visible from the reverse.
            m.box(3,1,4,5,4,5,WOOD)
            for x,y in ((1,5),(4,4),(7,5)):
                m.box(x,y,2,2,7,4,GRAIN);m.box(x,y+5,1,2,2,2,WOOD)
            m.box(1,4,5,8,2,2,IRON);m.box(2,6,6,4,2,1,WOOD)
            m.box(5,7,6,4,2,1,WOOD)
    else:
        if foot:
            # A travelling coffer stands on a brass lion's split paw. The
            # rounded heel, iron shoe and three separate toes carry its weight.
            m.cross_section(2,2,2,7,6,4,WOOD)
            m.box(3,2,6,5,3,3,IRON);m.box(2,4,4,7,2,2,BRASS)
            for x,y in ((1,7),(4,8),(7,7)):
                m.box(x,y,0,2,4,3,BRASS);m.box(x,y+3,0,2,1,1,IRON)
        else:
            # Open bow of a warded key with jagged bit and a leather grip.
            m.box(3,1,5,4,3,4,WOOD)
            m.box(1,3,4,8,2,3,BRASS);m.box(1,4,3,2,4,3,BRASS)
            m.box(7,4,3,2,4,3,BRASS);m.box(2,7,3,6,2,2,BRASS)
            m.box(4,8,3,2,5,2,IRON);m.box(6,10,3,3,1,2,BRASS)
            m.box(6,12,3,2,1,2,BRASS)
    return m


def generate(out):
    out.mkdir(parents=True,exist_ok=True)
    faces={"canvas":canvas_face,"lintel":keystone_face,"pollard":pollard_face,
           "peddler":toll_mask,"croft":shutter_face,"coffer":gilt_lid}
    for kind, sculpt in faces.items():
        sculpt().save(out,kind+"-face",PREFIX)
        limb(kind,False).save(out,kind+"-hand",PREFIX)
        limb(kind,True).save(out,kind+"-foot",PREFIX)


if __name__=="__main__":
    parser=argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--out",type=Path,default=runtime_path("zz-nova-fieldcraft")/"models")
    generate(parser.parse_args().out)
