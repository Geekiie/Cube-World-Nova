"""Carve the hoist and free, forked fly of the Crownback's little manor."""
from asset_paths import runtime_path
from grove_models import Cub


def cloth(fly):
    w=13 if fly else 7
    m=Cub(w,5,9)
    for x in range(w):
        y=2+(x//5)%2 if fly else 2-int(x>=3)
        for z in range(1,8):
            if fly and x>=w-7 and abs(z-4)<=(x-(w-7))//2:
                continue
            ochre=(207,143,68) if z in (1,7) else (165,85,48)
            if (x+int(fly)*7)%7 in (0,1):ochre=(183,100,52)
            if not fly and x<=1:ochre=(212,164,87)
            m.box(x,y,z,1,1,1,ochre)
        if fly and x in (4,5,6):
            m.box(x,y,6,1,1,1,(221,168,90))
    return m


if __name__=="__main__":
    out=runtime_path("zzz-nova-motion")/"models"
    cloth(False).save(out,"50-crownback-hoist","")
    cloth(True).save(out,"51-crownback-swallowtail","")
