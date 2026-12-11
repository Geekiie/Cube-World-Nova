"""Check legacy coarse landscape files and their compact discovery representation.

Read-only input. The old map format stores compressed RGB voxels, an independent discovery
bit, and the region record. The living-map form uses the same v1 record with zero model size.
"""
import argparse
import json
from pathlib import Path
import sqlite3
import struct
import zlib

HEADER=struct.Struct("<iiiBiii")
REGION=struct.Struct("<ii?3xffii")


def inspect(raw):
    assert len(raw)>=HEADER.size+28
    version,x,y,visited,sx,sy,sz=HEADER.unpack_from(raw)
    assert version==1 and visited in (0,1) and min(sx,sy,sz)>=0
    start=HEADER.size
    if sx and sy and sz:
        (length,)=struct.unpack_from("<i",raw,start)
        assert length>0 and start+4+length+28==len(raw)
        voxels=zlib.decompress(raw[start+4:start+4+length])
        assert len(voxels)==sx*sy*sz*3
        start+=4+length
    assert len(raw)-start==28
    return (x,y,visited),(sx,sy,sz),raw[start:]


def verify(path):
    db=sqlite3.connect(path.resolve().as_uri()+"?mode=ro",uri=True)
    try:
        rows=db.execute("SELECT key,value FROM blobs WHERE key GLOB 'land[0-9]*_[0-9]*' OR key GLOB 'nova/charts/v1/*/land[0-9]*_[0-9]*'").fetchall()
    finally:
        db.close()
    assert rows,"Expected actual archived map rows"
    visible=[]
    projected=0
    for key,data in rows:
        head,size,region=inspect(data)
        assert REGION.size==len(region)
        tile=key.rsplit("/",1)[-1][4:]
        gx,gy=map(int,tile.split("_"))
        # Historical voxel origins may be shifted inside the cell. They survive
        # whole when the old coarse cache is reduced to its native discovery bit.
        compact=HEADER.pack(1,*head,0,0,0)+region
        new,dimensions,record=inspect(compact)
        assert new==head and record==region and dimensions==(0,0,0)
        if head[2]:
            visible.append(dict(tile=[gx,gy],native_origin=head[:2],old_dimensions=size,old_bytes=len(data)))
            projected+=len(compact)
    return dict(database=path.name,rows=len(rows),stored_bytes=sum(len(v) for _,v in rows),
                visited=visible,projected_scoped_bytes=projected,per_visited_record=53)


if __name__=="__main__":
    p=argparse.ArgumentParser(description=__doc__)
    p.add_argument("paths",nargs="+",type=Path)
    args=p.parse_args()
    print(json.dumps([verify(file) for file in args.paths],indent=2))
