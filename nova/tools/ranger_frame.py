"""Build the willow trapping frame, thimbles and hemp binding in its original CUB slot."""
from pathlib import Path
import argparse
from asset_paths import runtime_path
from grove_models import Cub

def frame():
    wood=(110,80,51)
    cut=(170,134,80)
    sap=(139,107,65)
    dark=(71,56,45)
    rope=(177,150,98)
    strand=(211,185,128)
    metal=(99,111,110)
    iron=(67,73,72)
    m=Cub(13,7,18)
    # A crooked fork and a shorter peg carry two turns of rope and a running noose.
    m.box(1,3,0,3,2,15,wood);m.box(1,3,14,2,2,3,wood);m.box(2,4,16,1,1,2,cut)
    m.box(3,3,11,1,2,3,sap);m.box(4,3,12,2,2,2,wood);m.box(5,3,13,1,2,2,cut)
    m.box(9,2,0,2,2,11,wood);m.box(10,2,10,1,2,2,cut)
    m.box(1,3,2,1,1,7,sap);m.box(3,4,6,1,1,4,dark)
    for x in (1,9):
        z=9 if x==1 else 8
        m.box(x-1,2,z,4,3,1,rope);m.box(x,2,z+1,3,3,1,strand)
        m.box(x-1,3,1,4,2,1,dark)
    for x,y,z in [(4,2,10),(5,2,9),(6,2,9),(7,2,8),(8,2,8)]:
        m.box(x,y,z,2,1,1,rope)
    # Worn iron thimble and the returning part of the rope. The gap in the loop stays open.
    m.box(4,1,8,2,1,2,metal);m.box(5,1,7,2,1,1,iron)
    for x,z in [(4,7),(3,6),(3,5),(3,4),(4,3),(5,3),(6,3),(7,4),(7,5),(7,6),(6,7)]:
        m.box(x,1,z,1,1,1,strand if (x+z)%3==0 else rope)
    m.box(5,1,7,1,1,2,rope);m.box(6,1,8,1,1,1,strand)
    m.box(7,2,6,1,1,2,rope);m.box(8,2,5,1,1,2,rope);m.box(8,2,4,1,1,1,strand)
    for x,y in [(0,4),(2,5),(8,3),(11,2)]:
        m.box(x,y,0,2,1,1,dark)
    return m

if __name__=="__main__":
    cli=argparse.ArgumentParser(description=__doc__)
    cli.add_argument("directory",type=Path,nargs="?",default=runtime_path("wollay-quests")/"models")
    out=cli.parse_args().directory;out.mkdir(parents=True,exist_ok=True)
    frame().save(out,"chains",prefix="")
