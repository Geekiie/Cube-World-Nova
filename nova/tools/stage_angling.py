"""Copy an existing angler to the measured approach of one generated fishing place for QA."""
import argparse
import csv
import json
from pathlib import Path
import shutil
import struct
import tempfile
import zlib

from release_living import sha256
from stage_expeditions import database, digest, land_hash, lookup, opened, store
from stage_landmarks import place_char, seed_for


def stage(source, world, slot, waters, family, output, weather, seller=None, supplier=None):
    if output.exists() or source == output or source in output.parents:
        raise ValueError("Choose a new independent output directory")
    if not world or world != Path(world).name:
        raise ValueError("Choose the saved world's existing name")
    seed=seed_for(source,world)
    with waters.open(encoding="ascii",newline="") as f:
        rows=list(csv.DictReader(f,delimiter="\t"))
    if supplier is not None:
        if seller or family or weather:
            raise ValueError("A supplier visit uses the saved clock and measured shop approach")
        stock=[r for r in rows if int(r["seed"])==seed and int(r["merchant_id"])==supplier and
               r["item"] in {"boat","hang-glider"} and int(r["quantity"])>0]
        if not stock:raise ValueError("No measured boat or glider stock for this seller in this seed")
        school=stock[0]
        point=tuple(int(school["approach_"+k])+shift for k,shift in zip("xyz",(.5,.5,.12)))
    elif seller:
        if weather or family:
            raise ValueError("Choose a recorded counter or a fishing habitat for one visit")
        rows=[r for r in rows if int(r["seed"])==seed and r["world"]==world and r["merchant_name"]==seller and
              int(r["merchant"]) and r["kind"] in {"purchase","sale-bag","sale-equipped","buyback"}]
        if not rows:raise ValueError("No accepted trade at this counter in this seed and world")
        school=rows[-1]
        point=tuple(float(school[k]) for k in "xyz")
    else:
        rows=[r for r in rows if r["family"]==family and int(r["seed"])==seed]
        if len(rows)!=1:
            raise ValueError("Expected one measured native school for this family and saved seed")
        school=rows[0]
        point=tuple(int(school[k])+shift for k,shift in zip("xyz",(.5,.5,.12)))
    names=("characters.db","worlds.db","world_"+world+".db","map_"+world+".db")
    output.parent.mkdir(parents=True,exist_ok=True)
    with tempfile.TemporaryDirectory(dir=output.parent,prefix=".watertrip-") as temporary:
        bundle=Path(temporary)/"visit"
        dest=bundle/"Save";dest.mkdir(parents=True)
        for name in names:
            # SQLite's snapshot includes committed data in an active WAL.
            with opened(source/name) as src,database(dest/name) as dst:src.backup(dst)
        with database(dest/names[0]) as db:
            before=zlib.decompress(lookup(db,str(slot)))
            after,who=place_char(before,seed,world,point)
            store(db,str(slot),zlib.compress(after))
        with database(dest/names[2]) as db:
            original_time=struct.unpack("<ii",lookup(db,"time"))
            staged_time=None
            if weather:
                gen=((seed*214013+2531011)>>16)&32767
                for day in range(original_time[0],original_time[0]+90):
                    if family=="storm-fish" and land_hash(gen^0x836bac,day,39)%11<2:
                        staged_time=(day,13*3600000)
                    elif family=="tide-leviathan" and (day+land_hash(gen,3,9))&7==4:
                        staged_time=(day,21*3600000)
                    if staged_time and staged_time>=original_time:break
                    staged_time=None
                if staged_time is None:
                    raise ValueError("Only the storm and full-moon families have a staged weather window")
                store(db,"time",struct.pack("<ii",*staged_time))
        origin="supplier" if supplier is not None else "counter" if seller else "school"
        manifest={"source":str(source),"world":world,"seed":seed,"slot":slot,origin:school,
                  "survey_sha256":sha256(waters),"input_character_sha256":digest(before),
                  "output_character_sha256":digest(after),"character":who,"source_clock":original_time,
                  "staged_clock":staged_time,"source_databases":{k:sha256(source/k) for k in names}}
        (bundle/"angling-visit.json").write_text(json.dumps(manifest,indent=2)+"\n",encoding="utf8")
        bundle.rename(output)
    return point


if __name__=="__main__":
    cli=argparse.ArgumentParser(description=__doc__)
    for key in ("source","output"):cli.add_argument("--"+key,type=Path,required=True)
    cli.add_argument("--world",required=True)
    cli.add_argument("--slot",type=int,default=0)
    origin=cli.add_mutually_exclusive_group(required=True)
    origin.add_argument("--waters",type=Path,help="Measured native angling sites")
    origin.add_argument("--counter-receipts",type=Path,help="Accepted native trade positions for the actual world")
    origin.add_argument("--stock",type=Path,help="Native seller stock and a measured walkable approach")
    cli.add_argument("--supplier",type=int,help="The merchant ID in the native stock survey")
    cli.add_argument("--seller",help="The seller named by a previously observed trade")
    cli.add_argument("--family",help="A measured world fishing family")
    cli.add_argument("--weather-window",action="store_true",help="Also stage a future naturally eligible storm afternoon or full-moon night")
    args=cli.parse_args()
    if not ((args.waters and args.family and not args.seller and args.supplier is None) or
            (args.counter_receipts and args.seller and not args.family and args.supplier is None) or
            (args.stock and args.supplier and not args.family and not args.seller)):
        cli.error("Pair --waters with --family, --counter-receipts with --seller, or --stock with --supplier")
    print(stage(args.source.resolve(),args.world,args.slot,(args.waters or args.counter_receipts or args.stock).resolve(),
                args.family,args.output.resolve(),args.weather_window,args.seller,args.supplier))
