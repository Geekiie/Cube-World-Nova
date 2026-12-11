"""Carve four bank and tide-line plants in the original RGB CUB format."""
import argparse
import math
import struct
from pathlib import Path
from asset_paths import runtime_path
from grove_models import Cub

PREFIX = "z" * 108 + "-shore-"

def strand(model, points, widths, colors):
    for index, (start, end) in enumerate(zip(points, points[1:])):
        dx, dy, dz = (end[i] - start[i] for i in range(3))
        steps = max(1, abs(dx), abs(dy), abs(dz))
        for step in range(steps + 1):
            xyz = [round(a + (b-a)*step/steps) for a,b in zip(start,end)]
            width = widths[index]
            model.box(*xyz, width, 1, 1, colors[index % len(colors)])

def reeds(winter=False):
    m = Cub(18,18,25)
    leaf = [(70,99,46),(89,112,48),(119,134,57),(139,149,70)]
    if winter:
        leaf = [(111,95,63),(135,119,75),(167,148,94),(190,173,119)]
    for i in range(13):
        phi = i * 2.399
        radius = (i % 4) + 3
        x,y = 8+round(math.cos(phi)*radius),8+round(math.sin(phi)*radius)
        h = 5+i*7%10
        endx=max(1,min(16,x+round(math.cos(phi)*4)))
        endy=max(1,min(16,y+round(math.sin(phi)*4)))
        strand(m,[(8+i%2,8,0),(x,y,4),(x,y,h-2),(endx,endy,h)], [2,2,1],leaf[i%3:]+leaf[:i%3])
    for i,(x,y,h) in enumerate([(6,5,19),(9,10,24),(12,10,17),(6,12,21)]):
        hue = (152,142,79) if winter else (116,130,62)
        strand(m,[(8,8,0),(x,y,h//2),(x,y,h-6),(x,y,h-2)], [1]*3, [hue])
        if winter:
            for zz in range(h-6,h-1):
                m.box(x-(zz+i)%2,y,zz,2+(zz+i)%2,2,1,(171+(zz%3)*11,144+(zz%2)*12,92))
            m.box(x,y,h-1,1,1,1,(217,194,141))
        else:
            for zz in range(h-7,h-2):
                m.box(x,y,zz,2,2,1,(105+12*(zz%2),72+6*(zz%3),42))
            m.box(x,y,h-3,1,1,2,(149,124,70))
    return m

def sedge():
    m=Cub(18,18,14)
    blades=[(64,96,56),(79,119,66),(99,140,77)]
    for i in range(19):
        angle=i*2.399
        dx,dy=math.cos(angle),math.sin(angle)
        reach=5+i%3;h=5+i%6
        def at(u,v):
            return (8+round(dx*u),8+round(dy*u),v)
        strand(m,[at(i%3,0),at(2,h//2),at(reach-2,h),at(reach,h-2)], [2,2,1],blades[i%3:]+blades[:i%3])
    for x,y,h in [(5,8,11),(10,7,13),(8,12,9)]:
        strand(m,[(8,9,1),(x,y,h-2),(x,y,h)],[1,1],[(104,135,69)])
        for dx,dy in [(-1,0),(1,0),(0,1),(0,-1)]:m.box(x+dx,y+dy,h-1,1,1,1,(207,193,146))
        m.box(x,y,h,1,1,1,(180,152,81))
    return m

def wrack():
    m=Cub(22,18,6)
    for shift in (0,1):
        strand(m,[(1,3+shift,0),(6,5+shift,0),(11,8+shift,1),(16,10+shift,2),(20,10+shift,1)], [2,2,2,1],
               [(112,99,72),(137,122,87),(150,136,97),(114,101,77)])
    strand(m,[(8,6,0),(9,10,1),(8,14,1),(5,15,0)],[2,2,1],[(104,93,68),(119,104,78)])
    for i,(x,y,dx,dy) in enumerate([(3,4,3,-2),(7,5,-2,4),(10,8,3,4),(14,9,1,-4),(14,10,-3,4),(18,11,-1,4)]):
        kelp=[(77,85,54),(99,108,64),(128,128,75)]
        strand(m,[(x,y,1),(x+dx//2,y+dy//2,2+i%2),(x+dx,y+dy,0)], [2,1],kelp[i%3:]+kelp[:i%3])
    for x,y in [(12,7),(13,5),(17,9)]:
        m.box(x,y,0,2,2,1,(174,165,129));m.box(x,y,1,1,2,1,(211,204,172))
    return m

def build(output):
    output.mkdir(parents=True,exist_ok=True)
    for name,model in {"marsh-rush":reeds(),"frosted-seedheads":reeds(True),"flowering-sedge":sedge(),"tide-wrack":wrack()}.items():
        (output/(PREFIX+name+".cub")).write_bytes(struct.pack("<iii",model.w,model.d,model.h)+model.pixels)

if __name__=="__main__":
    parser=argparse.ArgumentParser(description=__doc__)
    parser.add_argument("output",type=Path,nargs="?",default=runtime_path("zz-nova-fieldcraft")/"models")
    build(parser.parse_args().output)
