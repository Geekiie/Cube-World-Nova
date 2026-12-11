"""Carve the moving evidence on the six dormant disguises."""
from asset_paths import runtime_path
from grove_models import Cub


def tent_tie():
    m=Cub(6,5,10)
    for z in range(3,10):
        m.box(2+(9-z)//4,2,z,1,2,1,(155,133,96))
    m.box(2,1,2,3,3,2,(184,163,117))
    m.box(3,1,0,1,2,2,(116,99,73))
    m.box(1,2,1,2,1,2,(168,147,103))
    return m


def cracked_key():
    m=Cub(7,3,6)
    m.box(1,1,0,5,2,5,(123,128,111))
    m.box(0,1,4,7,2,2,(144,144,122))
    for x,z in ((1,3),(2,2),(4,2),(5,3)):
        m.box(x,0,z,1,2,1,(166,153,116))
    m.box(3,0,1,1,2,3,(78,85,79))
    return m


def flexing_root():
    m=Cub(9,10,6)
    for j in range(9):
        x=2+(j//3)%2;y=9-j;z=2 if j<3 else 1 if j<6 else 0
        m.box(x,y,z,3 if j<6 else 2,1,2,(113,80,48))
        m.box(x+1,y,z+2,1,1,1,(141,106,65))
    m.box(6,3,0,2,3,2,(92,70,44))
    m.box(4,5,1,3,2,1,(122,91,55))
    return m


def false_weight():
    m=Cub(6,5,11)
    for z in range(5,10):
        m.box(2,2,z,1+(z%2),1,1,(148,131,93))
    m.box(1,1,3,4,3,2,(151,115,57))
    m.box(0,1,1,6,3,2,(182,142,66))
    m.box(1,0,1,4,1,2,(204,161,75))
    m.box(1,1,0,4,3,1,(134,107,53))
    m.box(2,2,10,2,1,1,(104,92,66))
    return m


def bad_shutter():
    m=Cub(8,3,7)
    for x in range(7):
        m.box(x,1,0,1,2,7,(121,92,62) if x%3 else (95,74,55))
    m.box(0,0,1,7,1,1,(98,77,57))
    m.box(0,0,5,7,1,1,(103,79,55))
    m.box(6,0,2,2,2,2,(123,120,95))
    return m


def rocking_clasp():
    m=Cub(7,3,7)
    m.box(1,1,5,5,2,2,(183,144,70))
    m.box(2,1,1,3,2,4,(174,132,62))
    m.box(1,1,0,5,2,2,(147,109,48))
    m.box(2,0,2,3,1,3,(207,164,81))
    m.box(3,0,3,1,1,2,(86,75,58))
    return m


if __name__=="__main__":
    out=runtime_path("zzz-nova-motion")/"models"
    for name,carve in (("58-tent-knot",tent_tie),("59-keystone-chevron",cracked_key),
                       ("60-pollard-toe",flexing_root),("61-toll-weight",false_weight),
                       ("62-croft-shutter",bad_shutter),("63-coffer-clasp",rocking_clasp)):
        carve().save(out,name,prefix="")
