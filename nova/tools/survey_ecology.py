"""Locate actual settled wildlife and disguises using a matched Nova dedicated host."""
from pathlib import Path
import argparse
from stage_landmarks import survey
from stage_expeditions import land_hash


def candidates(seed, center, per_kind=26):
    generation=((seed*214013+2531011)>>16)&32767
    names=("canvas-maw","hollow-pollard","toll-collector","walking-croft","lintel-maw",
           "giltjaw-coffer","grazing-meadow","grove-nursery","listening-rook","border-fight")
    groups={name:[] for name in names}
    for dx in range(-72,73):
        for dy in range(-72,73):
            zx,zy=center[0]+dx,center[1]+dy
            h=land_hash(generation^0x6475636b,zx,zy)
            appearance=land_hash(generation^0x6d6177,zx,zy)
            cave=((zy^generation)&3)==0 and ((zx^(generation>>5))&3)==0
            labels=[]
            if cave and h%3==0:labels.append(names[4+appearance%2])
            if h%5==1:labels.append("border-fight")
            if h%11<=1:
                local=(h//11)%4
                labels.append(names[appearance%4] if local==3 else names[6+local])
            for name in labels:groups[name].append((dx*dx+dy*dy,zx,zy))
    # Interleave leads. The host stops generating subsequent candidates for a
    # type after observing a real spawn and finding a dry, supported approach.
    leads=[(rank,name,x,y) for name,pairs in groups.items()
           for rank,(_,x,y) in enumerate(sorted(pairs)[:per_kind])]
    return [(name,x,y,0,0,0) for _,name,x,y in sorted(leads)]


if __name__=="__main__":
    p=argparse.ArgumentParser(description=__doc__)
    p.add_argument("distribution",type=Path)
    p.add_argument("game",type=Path)
    p.add_argument("world_db",type=Path)
    p.add_argument("output",type=Path)
    p.add_argument("--seed",type=int,default=2015)
    p.add_argument("--zone",nargs=2,type=int,default=(32580,32773))
    a=p.parse_args()
    a.output.mkdir(parents=True,exist_ok=False)
    req=a.output/"wildlife.tsv"
    req.write_text(f"# Display seed {a.seed}, wildlife habitats and underground imitations.\n"+
                   "".join(" ".join(map(str,row))+"\n" for row in candidates(a.seed,a.zone)),encoding="ascii")
    survey(a.distribution.resolve(),a.game.resolve(),req,a.output/"generated",a.seed,source_world=a.world_db.resolve())
