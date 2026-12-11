"""Survey generated sites with an isolated host, then stage copies of captured characters at its measured approaches."""
import argparse
import csv
import json
import os
from pathlib import Path
import shutil
import sqlite3
import struct
import subprocess
import tempfile
import zlib

from release_living import OWNED, sha256
from stage_expeditions import FIXED,MID,START,RECORD,Reader,character_layout,database,opened,lookup,store,digest,land_hash,map_towns,chart_regions


def seed_for(save,world):
    with opened(save/"worlds.db") as db:
        for key,value in db.execute("SELECT key,value FROM blobs"):
            if not key.isdecimal():continue
            r=Reader(value)
            title=r.string()
            seed=r.integer()
            if title==world:return seed
    raise ValueError("No captured world with the supplied name")


def saved_geography(db):
    return {key:(lookup(db,"nova/living-world/"+key) or b"").hex() for key in ("layout","market-territories")}


def road_grade(key,x,y):
    gx,gy=x//256,y//256
    fx,fy=(min(120,max(0,n%256-68)) for n in (x,y))
    def land(i,j):return 22+land_hash(key,i,j)%55
    a=land(gx,gy)*(120-fx)+land(gx+1,gy)*fx
    b=land(gx,gy+1)*(120-fx)+land(gx+1,gy+1)*fx
    grade=(a*(120-fy)+b*fy)//14400
    dist=max(abs(x-MID),abs(y-MID))-424
    court=38+key%19
    return court if dist<=0 else court+int((grade-court)*dist/256) if dist<256 else grade


def candidates(seed,gen,world,save,index=0):
    ckey=land_hash(gen,791,187)
    rows=[]
    def add(kind,point):
        x,y,z=point
        rows.append((kind,x//256,y//256,x,y,z))
    # Every monument's authored foundation takes its datum from the Crown road ninety-six blocks north.
    for kind,u in zip(("engine","giants","celestial","dwarven","old-grove"),(-46720,-46208,-45696,-45184,-47488)):
        x,y=MID+u,MID+96-22
        if kind=="old-grove":y=MID+96-13
        grade=road_grade(ckey,x,MID)
        if kind=="dwarven":grade-=int(8*10/15)
        add(kind,(x,y,grade+1))
    x,y=MID-3591,MID+50
    add("ash-inn",(x,y,road_grade(ckey,x,y)+1))
    x,y=MID-85,MID
    add("crown-city",(x,y,road_grade(ckey,x,y)+1))
    x,y=MID-438,MID
    add("crown-gate",(x,y,road_grade(ckey,x,y)+1))
    with opened(save/"characters.db") as db:
        chart_owner=lookup(db,"nova/wollay-quests/traveler/"+str(index))
    with opened(save/("map_"+world+".db")) as db:
        regions=chart_regions(db,seed,chart_owner)
        towns=map_towns(regions,gen)
        if START not in towns:raise ValueError("The captured starter town lacks a native map record")
        add("town",(START[0],START[1]-79,towns[START]["grade"]+2))
        # The town generator owns the complete floor stack in the central zone.
        for x,y in sorted(towns,key=lambda k:(k[0]-START[0])**2+(k[1]-START[1])**2)[:16]:
            rows.append(("lake",x//256,y//256,0,0,0))
        regions={k:v for k,v in regions.items() if len(v)==4+64*64*14+64*RECORD.size}
    sx,sy=START[0]//256,START[1]//256
    rare={k:[] for k in ("hill","grove","meteor","sea")}
    for dx in range(-128,129):
        for dy in range(-128,129):
            zx,zy=sx+dx,sy+dy
            raw=regions.get(f"reg{zx//64}_{zy//64}")
            # One serialized tile flag byte precedes the structure-kind byte.
            if raw and raw[5+14*((zx%64)*64+zy%64)]!=0:continue
            key=land_hash(gen+191,zx,zy)
            opts=[]
            if ((zy^gen)&3)==0 and ((zx^(gen>>5))&3)==0 and key%3==0:opts.append("hill")
            hashs=land_hash(gen^0x515ad3,zx,zy)
            if hashs%11<3 and 1+(hashs//11)%6==4:opts.append("meteor")
            if key%61==0:opts.append("sea")
            gx,gy=zx//6,zy//6
            h=(seed^(gx*0x6d2b79f5)^(gy*0x1b873593))&0xffffffff
            h=((h^(h>>16))*0x45d9f3b)&0xffffffff;h^=h>>16
            q=((seed^(zx*73856093)^(zy*19349663))*1103515245)&0x7fffffff
            if zx%6==h%6 and zy%6==(h//6)%6 and q%12==3:opts.append("grove")
            for kind in opts:rare[kind].append((dx*dx+dy*dy,zx,zy))
    for kind,limit in (("hill",64),("grove",90),("meteor",65),("sea",200)):
        for _,zx,zy in sorted(rare[kind])[:limit]:rows.append((kind,zx,zy,0,0,0))
    return rows


def make_request(save,world,request,index=0):
    seed=seed_for(save,world)
    gen=((seed*214013+2531011)>>16)&32767
    if seed!=2015:raise ValueError("This itinerary targets the seed-2015 captured playtest")
    rows=candidates(seed,gen,world,save,index)
    with request.open("x",encoding="ascii",newline="\n") as f:
        f.write(f"# Display seed {seed}, generation {gen}. kind zx zy preferred_x preferred_y preferred_foot_z\n")
        for row in rows:f.write(" ".join(map(str,row))+"\n")
    print(f"{len(rows)} bounded requests for seed {seed}: {request}")


def survey(dist,game,request,work,seed=2015,quiet=False,source_world=None):
    if work.exists() or any(work.is_relative_to(p) for p in (dist,game)):raise ValueError("Choose a new disposable survey directory")
    if (dist/"Save").exists() or not (dist/"nova/engine-pack/build-sha256.json").is_file():raise ValueError("Supply a clean matched SDK distribution")
    spec=json.loads((dist/"nova/engine-pack/pack.json").read_text(encoding="utf-8"))
    if not any("75-expedition-site-survey.patch" in p for m in spec["mods"] for p in m.get("patches",())):
        raise ValueError("The supplied build predates the offline survey mode")
    if "NOVA_EXPEDITION_SURVEY".encode("utf-16le") not in (dist/"NovaServer.exe").read_bytes():
        raise ValueError("The server executable lacks the offline survey entry point")
    if not request.read_text(encoding="ascii").startswith(f"# Display seed {seed},"):raise ValueError("Survey request and server seed differ")
    shutil.copytree(dist,work)
    for name in OWNED:shutil.copyfile(game/name,work/name)
    (work/"Save").mkdir()
    if source_world is not None:
        # SQLite backup includes any committed journal content while leaving
        # the supplied original untouched. The host owns only the copy.
        expected=f"world_server_{seed}.db"
        if not source_world.is_file():raise ValueError("Missing source world database")
        if source_world.name!=expected:
            if not source_world.name.startswith("world_") or source_world.suffix!=".db" or not (source_world.parent/"worlds.db").is_file():
                raise ValueError("Supply a dedicated save or a registered local world database")
            if seed_for(source_world.parent,source_world.stem[6:])!=seed:
                raise ValueError("The local world's registered display seed differs from the requested seed")
        with opened(source_world) as reader,database(work/"Save"/expected) as writer:
            reader.backup(writer)
    (work/"server.cfg").write_text(f"{seed}\n",encoding="ascii")
    local=work/"survey-request.tsv";shutil.copyfile(request,local)
    # Use the actual compiled Resolve and Pack methods with the same plan representation as the normal launcher.
    cmd=r"""$ErrorActionPreference='Stop'
    $dir=(Get-Location).ProviderPath
    [Environment]::CurrentDirectory=$dir
    $t=[Reflection.Assembly]::Load([IO.File]::ReadAllBytes((Join-Path $dir 'Cube World Mod Launcher.exe'))).GetType('Launcher',$true)
    $flags=[Reflection.BindingFlags]'NonPublic,Static'
    $mods=$t.GetMethod('Resolve',$flags).Invoke($null,$null)
    $argsForHash=[object[]]::new(1)
    $argsForHash[0]=$mods
    $fp=$t.GetMethod('Pack',$flags).Invoke($null,$argsForHash)
    [IO.File]::WriteAllLines((Join-Path $dir 'survey.plan'),[string[]](@($fp)+@($mods|ForEach-Object {$_.id})),[Text.UTF8Encoding]::new($false))"""
    subprocess.run(["powershell.exe","-NoProfile","-NonInteractive","-Command",cmd],cwd=work,check=True,creationflags=subprocess.CREATE_NO_WINDOW)
    env={**os.environ,"NOVA_PLAN":str(work/"survey.plan"),"NOVA_EXPEDITION_SURVEY":str(local)}
    for name in ("NOVA_CHECK","NOVA_WALK_FIXTURE","NOVA_FIELD_SURVEY"):env.pop(name,None)
    with (work/"survey-host.log").open("wb") as log:
        subprocess.run([str(work/"NovaServer.exe")],cwd=work,env=env,stdout=log,stderr=subprocess.STDOUT,
            stdin=subprocess.DEVNULL,creationflags=subprocess.BELOW_NORMAL_PRIORITY_CLASS|subprocess.CREATE_NO_WINDOW,timeout=1800,check=True)
    results=work/"survey-request.tsv.results.tsv"
    with opened(work/"Save"/f"world_server_{seed}.db") as db:geography=saved_geography(db)
    results.with_suffix(".world.json").write_text(json.dumps({
        "seed":seed,"geography":geography,"server_sha256":sha256(work/"NovaServer.exe"),
        "source_world":str(source_world.resolve()) if source_world else None,
        "results_sha256":sha256(results)},indent=2)+"\n",encoding="utf-8")
    if not quiet:print(results.read_text(encoding="ascii"))


ACTIONS={
    "hill":"Walk around the hill, climb its flank, stand still on the moss, then aim at the warm keystone at the target and press R. Stay on the body through the rise and fight its awakened form.",
    "grove":"Aim at the spiral Thorn Tree and press R. Speak to Archdruid Kendu, examine the Rune Stone, then examine the dormant Rune Portal. Watch both druids channel for 5.2 seconds, use the lit crossing and speak to the rider Damarin.",
    "engine":"Walk into the iron housings, approach the stone table five blocks east and six north of the monument center, examine its text with R, then inspect the nearby relic.",
    "giants":"Pass the tall stone lintels and inspect the tablet. Look for the Caern Bearer and the local tribute. Retain the clue for the three arches.",
    "celestial":"Walk between the paired pillars to the inscription, inspect the luminous ring, encounter the Meridian Owl and retrieve the local artifact.",
    "dwarven":"Follow the descending ramp south, inspect the underground tablet, encounter the Last Sealwright and recover the relic beside the entry.",
    "old-grove":"Notice the watcher and branches. After actually learning the civilization words on a continuous save, cross shade, star and root arches in that order. The copy begins with the source character's knowledge.",
    "ash-inn":"Approach the mossy inn, inspect the leaf table at Crown-relative (-3591,53), use the bell at (-3579,51), then inspect the seal at (-3578,60). Enter the opened archive. The seal and ledgers are untouched.",
    "lake":"Walk along the dry bank, identify actual submerged Abyss fish toward the measured target, use glowing bait and an acquired rod, cast with the ordinary binding, hook, manage strain and land the fish.",
    "crown-city":"Walk from the central street to an occupied shop or guild booth, use R, then follow the road to the expedition tower. This copy uses the separately named existing high-level character source.",
    "crown-gate":"Approach the west admission gate with the original character and observe the level-80 rule. Walk away and speak with the gate staff.",
    "sea":"Swim or launch an acquired boat on the open-water surface and follow the Sounding Coil's wake. Stay in the measured deep-water region to observe its surface, dive and return.",
    "meteor":"Look at the low barrow and the three marks in its lintel. Watch the actual meteor impacts, approach their debris and inspect the stars and entrance after it changes.",
    "town":"Walk the street from the normal gate into the starter town, pass a warm lamp and speak to a resident.",
    "town-clear-night":"Walk out from the lanterns to the unlit path and look back at the town at default brightness.",
    "town-rain":"Watch the onset of the natural thunder front. Follow residents to shelter, observe the market and then enter the inn.",
}

FIELD_ACTIONS={
    "red-watch":"Follow the alarm with a second traveler. Fight both scouts, then the bell keeper, inspect the restored beacon and return after morning.",
    "canvas-maw":"Approach the stitched tent slowly, pause to listen, then move between its guy lines when the canvas lashes.",
    "lintel-maw":"Approach the lintel in the underground alcove. Back out from the crossbeam as the arch drops.",
    "hollow-pollard":"Pause off the woodland path and watch the hollow tree. Evade the crooked root when the sod stirs.",
    "toll-collector":"Approach the peddler by its shaded stall. Step aside as coins skitter along a narrow lane.",
    "walking-croft":"Walk toward the shuttered cottage. Get clear of the ring of dust before its masonry lands.",
    "giltjaw-coffer":"Give the brass-bound coffer a wide berth. Step behind it when the lid and latch start to shiver.",
    "grazing-meadow":"Watch the wolf and hare from the edge of the meadow. Return after nightfall to observe their rest.",
    "grove-nursery":"Visit the fawn over three in-game days in the same world and observe its growth on return.",
    "listening-rook":"Approach quietly, hold the sneak stance and return after startling the rook to compare its behavior.",
    "border-fight":"Observe the ranger and raider. Intervene and return to the same border after the fight.",
    "sky-whale":"Follow the whale through the low arc of its flight. Listen for the close call and locate it again on the next pass.",
    "castle-turtle":"Approach Crownback from the side. Follow the walking fortress past a fixed landmark and watch its gait.",
    "night-fox":"Approach the woodland after dusk and follow the fox's moving trail between the trees.",
    "sleeping-dragon":"Approach the resting dragon in daylight. Watch from the mountainside as night falls.",
    "veil-crossing":"Wait at the broken bank, walk the ghost bridge when it forms and find the traveler on the crossing.",
    "fracture-stair":"Walk from the base onto the stepped arc. Follow the moving constellation and try the rising air.",
    "phantom-ship":"Walk out on the jetty, board the returning vessel, ride it away from shore and return to the pier.",
    "flower-migration":"Wait outdoors for the leading flowers, then follow the moving band over the next ridge.",
    "hollow-moon":"Watch the tidal arch at the shoreline, walk into the exposed chamber and return to the beach.",
    "world-tree":"Walk beneath the flowering branches and find the moonblossom and the visiting hares by sound and sight.",
    "lightning-field":"Watch the copper field during a thunderstorm and approach the storm elemental during a gap between strikes.",
    "winter-ford":"Approach from the dry bank, cross the frozen ford on foot and inspect where it rejoins the far shore.",
    "aurora-vault":"Watch the seal under the aurora, wear an earned pendulum, follow its pulse and go inside.",
    "migrant-roost":"Find the travelers' roost and watch the local seasonal flock come to rest.",
    "desert-seedbed":"Find living flowers and new growth in the spring sand. Approach the bloom and examine what can be gathered.",
}


def field_date(gen,start,kind,target_z=None,target_x=None,zone=None):
    omens=("veil-crossing","fracture-stair","phantom-ship","flower-migration","hollow-moon","world-tree")
    for day in range(max(start,0),max(start,0)+3000):
        season=((day+((gen>>4)&31))//8)&3
        sky=land_hash(gen^0x8dd3c5,day,17)
        red=((day+land_hash(gen,3,9))&7)==4 and sky%4==0
        aurora=not red and sky%33!=7 and sky%23==5
        fair_night=not red and sky%33!=7 and sky%23!=5
        if kind=="red-watch" and red:return day,19*3600000+8*60000
        if kind in omens:
            choice=1+land_hash(gen^0x5aed83b,day,29)%29
            if choice!=1+omens.index(kind):continue
            if kind=="flower-migration":
                if target_x is None:raise ValueError("A measured bed is required for the migrating meadow")
                shift=(land_hash(gen^0x5aed83b,day,29)>>12)%42
                # The front advances five blocks per world minute. Stand by the
                # bed three minutes before the first outer petals start to open.
                first=max(650,650+(target_x%1024+56-shift-64+4)//5)
                if first+15>=720 and land_hash(gen^0x836bac,day,39)%11<2:continue
                return day,(first-3)*60000
            if kind=="fracture-stair":return day,649*60000
            if fair_night:return day,1149*60000
        elif kind=="aurora-vault":
            if aurora:return day,1145*60000
        elif kind=="lightning-field":
            if land_hash(gen^0x836bac,day,39)%11<2:return day,727*60000
        elif kind=="winter-ford":
            if season==3:return day,10*3600000
        elif kind=="desert-seedbed":
            if season==0:return day,10*3600000
        elif kind=="sleeping-dragon":return day,1135*60000
        elif kind=="night-fox":return day,1142*60000
        elif kind=="migrant-roost":
            if target_z is None:raise ValueError("A measured elevation is required for a migratory roost")
            if (target_z>=48)==(season>=2):return day,10*3600000
        elif kind=="sky-whale":
            if zone is None:raise ValueError("The whale's home zone is required for its low arc")
            phase=(land_hash(gen,*zone)%997)/997.
            low=720+((.5-phase)%1)*360
            return day,round((low-6)*60000)
        elif kind in ('castle-turtle', 'canvas-maw', 'lintel-maw', 'hollow-pollard', 'toll-collector', 'walking-croft', 'giltjaw-coffer', 'grazing-meadow', 'grove-nursery', 'listening-rook', 'border-fight'):return day,10*3600000
    raise ValueError("Could not find a naturally occurring window for "+kind)


def date_for(gen,start,kind):
    for day in range(max(0,start),max(0,start)+3000):
        if kind=="town-rain":
            if land_hash(gen^0x836bac,day,39)%11<2:return day,14*3600000
        else:
            k=land_hash(gen^0x8dd3c5,day,17)
            red=((day+land_hash(gen,3,9))&7)==4 and k%4==0
            meteor=not red and k%33==7
            if kind=="meteor" and meteor:return day,1199*60000
            if kind=="town-clear-night" and not red and not meteor and k%23!=5:
                # At minute zero of a half-hour no local rain front has started.
                return day,22*3600000
    raise ValueError("Weather search exhausted")


def place_char(raw,seed,world,pos):
    name,_,places,last,_,_=character_layout(raw)
    if last!=(seed,world) or last not in places:raise ValueError("The captured character belongs to another world")
    before=struct.unpack_from("<3q",raw,4)
    xyz=struct.pack("<3q",*(round(n*FIXED) for n in pos))
    target=bytearray(raw)
    offset=places[last]
    target[4:28]=xyz;target[offset:offset+24]=xyz
    if not all(raw[i]==target[i] for i in range(len(raw)) if not (4<=i<28 or offset<=i<offset+24)):
        raise ValueError("Unrelated character data changed")
    return bytes(target),{"name":name,"level":struct.unpack_from("<i",raw,48)[0],
        "before":[v/FIXED for v in before],"after":pos,"byte_ranges":[[4,28],[offset,offset+24]]}


def stage(source,world,index,results,output,crown,observed_only=False,only=()):
    if output.exists() or source in output.parents or world!=Path(world).name or not world:raise ValueError("Choose an unused independent output path and plain world name")
    with results.open(encoding="ascii",newline="") as f:cases={r["kind"]:r for r in csv.DictReader(f,delimiter="\t")}
    weather={"town-rain","town-clear-night"}
    required=((set(only)-weather)|({"town"} if set(only)&weather else set())) if only else set(ACTIONS)-weather
    missing=sorted(required-cases.keys())
    if not cases or (missing and not observed_only):raise ValueError("Incomplete native survey: "+", ".join(missing))
    seed=seed_for(source,world)
    if seed!=2015:raise ValueError("Seed-2015 save required")
    gen=((seed*214013+2531011)>>16)&32767
    if any(int(r["seed"])!=seed or int(r["generation"])!=gen for r in cases.values()):raise ValueError("Survey seed mismatch")
    output.parent.mkdir(parents=True,exist_ok=True)
    dbs=("characters.db","worlds.db","world_"+world+".db","map_"+world+".db")
    with tempfile.TemporaryDirectory(prefix=".nova-landmarks-",dir=output.parent) as folder:
        scratch=Path(folder);original=scratch/"original";original.mkdir();bundle=scratch/"bundle";bundle.mkdir()
        for file in dbs:
            with opened(source/file) as reader,database(original/file) as writer:reader.backup(writer)
        with opened(original/dbs[2]) as db:
            if lookup(db,"nova/living-world/layout")!=b"\x04":raise ValueError("Survey requires a fresh living-geography world")
            receipt=results.with_suffix(".world.json")
            if receipt.is_file():
                measured=json.loads(receipt.read_text(encoding="utf-8"))
                if measured["seed"]!=seed or measured["results_sha256"]!=sha256(results) or measured["geography"]!=saved_geography(db):
                    raise ValueError("Survey and captured traveler use different geography. Survey a copy of this travelerâ€™s world.")
            clock=lookup(db,"time")
            day,ms=struct.unpack("<ii",clock) if clock else (0,12*3600000)
        with opened(original/dbs[0]) as db:
            base=zlib.decompress(lookup(db,str(index)));owner=lookup(db,"nova/wollay-home/owner/"+str(index))
        high=None
        if "crown-city" in cases and (not only or "crown-city" in only):
            with opened(crown/"characters.db") as db:
                high=zlib.decompress(lookup(db,str(index)))
                if not owner or lookup(db,"nova/wollay-home/owner/"+str(index))!=owner or struct.unpack_from("<i",high,48)[0]<80:
                    raise ValueError("Crown character must share the source identity and already meet level 80")
        if "town" in cases:cases.update({k:cases["town"] for k in ("town-rain","town-clear-night")})
        if only:cases={k:r for k,r in cases.items() if k in only}
        manifest={"world":world,"seed":seed,"generation":gen,"capture":str(source),"character_slot":index,
            "crown_character_capture":str(crown),"original_snapshot_sha256":{n:sha256(original/n) for n in dbs},
            "native_survey_sha256":sha256(results),"source_clock":[day,ms],"missing_survey_cases":missing,"scenarios":{}}
        for kind,r in cases.items():
            target=bundle/kind/"Save";target.mkdir(parents=True)
            for file in dbs:shutil.copyfile(original/file,target/file)
            char=high if kind=="crown-city" else base
            pos=(int(r["x"])+.5,int(r["y"])+.5,int(r["z"])+.12)
            rewritten,who=place_char(char,seed,world,pos)
            with database(target/dbs[0]) as db:
                store(db,str(index),zlib.compress(rewritten))
                assert zlib.decompress(lookup(db,str(index)))==rewritten
            when=None
            if kind in ("meteor","town-rain","town-clear-night") or kind in FIELD_ACTIONS:
                when=field_date(gen,day,kind,int(r["target_z"]),int(r["target_x"]),(int(r["zx"]),int(r["zy"]))) if kind in FIELD_ACTIONS else date_for(gen,day,kind)
                with database(target/dbs[2]) as db:
                    store(db,"time",struct.pack("<ii",*when))
                    assert struct.unpack("<ii",lookup(db,"time"))==when
            manifest["scenarios"][kind]={"character":who,"input_character_sha256":digest(char),
                "output_character_sha256":digest(rewritten),"staged_world_clock":when,
                "actual_native_zone":[int(r["zx"]),int(r["zy"])],"measured_target":[int(r["target_"+v]) for v in "xyz"],
                "control_sequence":(FIELD_ACTIONS if kind in FIELD_ACTIONS else ACTIONS)[kind]}
        shutil.copyfile(results,bundle/"generated-sites.tsv")
        (bundle/"manifest.json").write_text(json.dumps(manifest,indent=2)+"\n",encoding="utf-8")
        bundle.rename(output)
        print(f"{len(cases)} measured, independent QA saves: {output}")


if __name__=="__main__":
    parser=argparse.ArgumentParser(description=__doc__)
    action=parser.add_subparsers(dest="task",required=True)
    start=action.add_parser("request")
    start.add_argument("--source",type=Path,required=True);start.add_argument("--world",default="alder")
    start.add_argument("--output",type=Path,required=True);start.add_argument("--character",type=int,default=0)
    run=action.add_parser("survey")
    for name in ("distribution","game","request","work"):run.add_argument("--"+name,type=Path,required=True)
    run.add_argument("--seed",type=int,default=2015)
    run.add_argument("--source-world",type=Path,help="Copy an existing dedicated save to check its original layout")
    make=action.add_parser("stage")
    for name in ("source","results","output"):make.add_argument("--"+name,type=Path,required=True)
    make.add_argument("--crown-character",type=Path,help="Separately captured level-80+ copy for the city interior")
    make.add_argument("--only",choices=tuple(ACTIONS)+tuple(FIELD_ACTIONS),action="append",default=[],help="Create just this next visit from the most recent real saved progress")
    make.add_argument("--world",default="alder");make.add_argument("--character",type=int,default=0)
    make.add_argument("--observed-only",action="store_true",help="Publish just the reached survey sites and record every remaining site")
    args=parser.parse_args()
    if args.task=="request":make_request(args.source.resolve(),args.world,args.output.resolve(),args.character)
    elif args.task=="survey":survey(args.distribution.resolve(),args.game.resolve(),args.request.resolve(),args.work.resolve(),args.seed,source_world=args.source_world)
    else:stage(args.source.resolve(),args.world,args.character,args.results.resolve(),args.output.resolve(),
               (args.crown_character or args.source).resolve(),args.observed_only,args.only)
