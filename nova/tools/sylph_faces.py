"""Sculpt the six Sylph faces and their weapon hand on Alpha's Elf and hand sockets."""
from asset_paths import runtime_path
from grove_models import Cub

TONES = ((139,202,174),(128,188,201),(167,181,206))
VEINS = ((218,223,150),(147,223,211),(225,176,203))
EYES = ((46,74,66),(43,70,81),(62,61,86))


def tint(rgb,n):
    return tuple(max(1,min(255,v+n)) for v in rgb)


def face(gender,style):
    # Original Alpha Elf heads live on 18x16x16 canvases at Y4..11 and Z2..9.
    # Its independent hair, authored hats, hand-held tools and camera already
    # register to these coordinates, including when the character looks down.
    m=Cub(18,16,16)
    skin,vein,eye=TONES[style],VEINS[style],EYES[style]
    broad=gender=='m'
    jaw=4 if broad else 5
    m.cross_section(jaw,5,2,18-2*jaw,6,2,tint(skin,-9))
    m.cross_section(4,4,4,10,8,4,skin)
    m.cross_section(5,4,8,8,7,2,tint(skin,3))
    # Forehead and cheek planes separate, with ears left uncovered beneath
    # the four ordinary Elf haircuts. Each face has a distinct profile.
    for right in (False,True):
        def side(x,y,z,w,d,h,col):
            m.box(18-x-w if right else x,y,z,w,d,h,col)
        side(4,7,5,2,4,3,skin)
        side(5,10,6,2,2,2,eye)
        side(5,11,6,1,1,1,vein)
        if broad:side(5,11,8,3,1,1,tint(skin,-33))
        if style==0:
            # Narrow hooked oak ears with a descending stem at the nape.
            side(2,6,6,3,3,2,skin);side(1,5,7,2,3,2,vein)
            side(0,4,8,2,2,2,tint(skin,-8));side(2,4,5,2,2,2,tint(skin,-20))
            side(4,10,4,2,2,1,tint(vein,-18))
        elif style==1:
            # Stream fins sweep down and back, with daylight between their tips.
            side(2,6,5,3,4,2,skin);side(1,4,6,2,4,2,vein)
            side(0,3,7,2,2,1,tint(skin,-12));side(1,3,3,2,3,2,tint(skin,-22))
            side(2,5,4,2,3,2,vein);side(4,10,5,1,2,1,tint(vein,-8))
        else:
            # The high moth-like ear fan has a cut under its lower lobe.
            side(3,6,5,2,3,4,skin);side(1,4,7,3,3,3,tint(skin,6))
            side(0,3,9,2,2,1,vein);side(1,6,4,2,3,2,tint(skin,-18))
            side(2,7,5,2,2,2,vein);side(5,10,4,1,2,1,vein)
    # A shallow projecting nose is visible in the half-turn. The mouth falls
    # below the eye line. Rear striations end at the neck under lifted hair.
    m.box(8,10,4,2,3,2,tint(skin,4))
    m.box(8,11,3,2 if broad else 1,1,1,tint(skin,-28))
    m.box(6+style,4,4,1,1,2,tint(skin,-14))
    m.box(10,4,5,1,1,2,tint(skin,-10))
    return m


def hand():
    m=Cub(5,6,4)
    m.cross_section(0,0,1,5,5,3,TONES[0])
    m.box(1,1,0,3,3,1,tint(TONES[0],-12))
    m.box(3,3,1,2,2,2,tint(TONES[0],-8))
    m.box(1,4,1,2,2,2,TONES[0])
    m.box(1,2,3,1,2,1,tint(VEINS[0],-15))
    return m


def generate(out):
    out.mkdir(parents=True,exist_ok=True)
    for gender in ('m','f'):
        for style in range(3):
            face(gender,style).save(out,'sylph-'+gender+str(style),prefix='')
    hand().save(out,'sylph-hand',prefix='')


if __name__=='__main__':
    generate(runtime_path('wollay-combat')/'models')
