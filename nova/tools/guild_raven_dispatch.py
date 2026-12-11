"""Carve the wax-sealed folded dispatch carried below a hall raven's right foot."""
from asset_paths import runtime_path
from grove_models import Cub

def carve(folder):
    slip=Cub(12,7,11)
    leather=(109,74,49)
    pale=(213,191,148)
    edge=(161,138,99)
    # Two loops around the ankle join a short thong. The folded page hangs free.
    slip.box(3,2,8,6,1,2,leather)
    slip.box(3,5,8,6,1,2,leather)
    for x in (3,8):
        slip.box(x,3,8,1,2,2,(138,98,62))
    slip.box(5,3,5,2,2,4,(154,117,73))
    slip.box(1,2,1,10,3,4,edge)
    slip.box(0,2,2,12,3,2,pale)
    slip.box(2,2,5,8,3,1,pale)
    slip.box(3,1,3,6,1,2,(232,211,164))
    slip.box(4,1,2,4,1,1,(184,156,111))
    slip.box(5,0,2,3,2,2,(143,63,48))
    slip.box(5,0,3,2,1,1,(192,96,61))
    slip.box(8,1,1,1,1,2,leather)
    # The folded corners read in both profiles. Wax shines on both exposed faces.
    slip.box(1,1,1,8,1,3,(216,192,145))
    slip.box(1,1,4,5,1,1,(244,219,164))
    slip.box(3,1,3,4,1,1,(164,133,94))
    slip.box(6,0,2,3,2,2,(156,54,39))
    slip.box(6,5,2,3,1,2,(150,58,42))
    slip.box(6,5,3,2,1,1,(210,105,66))
    slip.save(folder,"the-ravens-signed-fold",prefix="z"*110+"-")

    # A low, open-bottomed slot fixes to the existing timber; its two brass clips leave the wax exposed.
    cradle=Cub(22,13,10)
    oak=(114,76,46);dark=(79,55,40);grain=(151,105,61);bronze=(147,112,61);edge=(191,151,82)
    for x in (2,16):
        cradle.box(x,0,0,4,6,3,dark)
        cradle.box(x,0,2,4,3,6,oak)
    cradle.box(0,1,3,22,10,2,dark)
    cradle.box(1,3,5,20,8,1,grain)
    cradle.box(0,0,4,22,2,6,oak)
    for x in (0,20):
        cradle.box(x,2,4,2,10,3,oak)
        cradle.box(x,2,7,2,6,1,grain)
    for x in (3,16):
        cradle.box(x,9,4,3,3,3,bronze)
        cradle.box(x,10,6,3,2,2,edge)
    cradle.save(folder,"nova-civic-dispatch-cradle",prefix="z"*112+"-")

    # Weathered low quarry wicket. A landing crossbar sits over the two braced and footed uprights.
    stand=Cub(19,15,28)
    for x in (3,13):
        stand.box(x-1,4,0,5,7,3,(108,107,93))
        stand.box(x,6,2,3,3,19,oak)
        stand.box(x,6,7,3,3,2,bronze)
    stand.box(2,6,10,15,2,2,grain)
    for k in range(4):
        stand.box(6+k,6,12+2*k,3,3,3,oak)
    stand.cross_section(0,4,20,19,7,5,oak)
    stand.box(1,5,25,17,4,1,grain)
    for x in (3,14):
        stand.box(x,4,20,2,7,5,bronze)
        stand.box(x,5,25,2,4,1,edge)
    stand.save(folder,"nova-civic-dispatch-stand",prefix="z"*112+"-")


if __name__=="__main__":
    carve(runtime_path("zz-nova-fieldcraft")/"models")
