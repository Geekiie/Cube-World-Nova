"""Submit prospective ranges to the native host and record the sites it actually generated."""
import argparse
from collections import defaultdict
from pathlib import Path

from stage_expeditions import land_hash
from stage_landmarks import FIELD_ACTIONS, survey


def ranges(seed,center,coast,radius):
    generation=((seed*214013+2531011)>>16)&32767
    candidates=defaultdict(list)
    omens=("veil-crossing","fracture-stair","phantom-ship","flower-migration","hollow-moon","world-tree")
    weather=("lightning-field","winter-ford","aurora-vault","meteor","migrant-roost","desert-seedbed")
    def add(kind,x,y):
        anchor=coast if kind in ("hollow-moon","phantom-ship","winter-ford") else center
        candidates[kind].append(((x-anchor[0])**2+(y-anchor[1])**2,x,y))
    for x in range(min(center[0],coast[0])-radius,max(center[0],coast[0])+radius+1):
        for y in range(min(center[1],coast[1])-radius,max(center[1],coast[1])+radius+1):
            legend=land_hash(generation+191,x,y)
            for kind,period,phase in (("castle-turtle",127,0),("night-fox",71,2),("sleeping-dragon",103,3)):
                if legend%period==phase:add(kind,x,y)
            whale=land_hash(generation^0x7768,x//4,y//4)
            if (whale>>8)%128==0 and x%4==whale%4 and y%4==(whale>>2)%4:add("sky-whale",x,y)
            sector=land_hash(generation^0x736561,x//4,y//4)
            if sector%5==0:
                kind=omens[(sector>>8)%6]
                if kind=="flower-migration" or (x%4==(sector>>14)%4 and y%4==(sector>>16)%4):add(kind,x,y)
            front=land_hash(generation^0x515ad3,x,y)
            if front%11<3:add(weather[(front//11)%6],x,y)
    return candidates


if __name__=="__main__":
    cli=argparse.ArgumentParser(description=__doc__)
    for name in ("distribution","game","output"):
        cli.add_argument("--"+name,required=True,type=Path)
    cli.add_argument("--seed",type=int,default=2015)
    cli.add_argument("--source-world",type=Path,help="Survey this captured world's geography and committed changes")
    cli.add_argument("--center",nargs=2,type=int,default=(32580,32772))
    cli.add_argument("--coast",nargs=2,type=int,default=(32560,32805))
    cli.add_argument("--only",choices=FIELD_ACTIONS,action="append")
    cli.add_argument("--skip",type=int,default=0)
    cli.add_argument("--count",type=int,default=32)
    cli.add_argument("--radius",type=int,default=160)
    args=cli.parse_args()
    kinds=list(dict.fromkeys(args.only or FIELD_ACTIONS))
    if args.skip<0 or args.count<=0 or args.count*len(kinds)>512:cli.error("Choose at most 512 native zone probes per run")
    if args.radius<1 or args.radius>600:cli.error("Choose a radius between 1 and 600 zones")
    args.output.mkdir(parents=True,exist_ok=False)
    probed=ranges(args.seed,args.center,args.coast,args.radius)
    request=args.output/"request.tsv"
    with request.open("x",encoding="ascii") as f:
        print(f"# Display seed {args.seed}, physical legend, shore and weather ranges.",file=f)
        for kind in kinds:
            for _,x,y in sorted(probed[kind])[args.skip:args.skip+args.count]:
                print(kind,x,y,0,0,0,file=f)
    survey(args.distribution.resolve(),args.game.resolve(),request,args.output.resolve()/"host",args.seed,source_world=args.source_world)
