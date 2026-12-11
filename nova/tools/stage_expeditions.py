"""Prepare isolated 2.2 living-world expedition saves from an actual captured solo character.

Coordinates, gear, stats and ledger rows in the manifest are staged QA inputs.
The game resolves Scar landing Z on its ordinary winding-lift operation.
"""
import argparse
from contextlib import contextmanager
import csv
import hashlib
import json
import math
from pathlib import Path
import shutil
import sqlite3
import struct
import tempfile
import zlib


FIXED = 65536
MID = 8388608
START = (MID-49152+1152, MID+1152)
ITEM = 280
EQUIP = 62
SCAR = struct.Struct("<4i3q2I")
RECORD = struct.Struct("<5ifqqf")
SCAR_FLOORS = (1,10,40,50,100,300)
NAMES=("head","neck","chest","feet","hands","shoulder","left hand","right hand","left ring","right ring","lamp","special","pet")


def digest(data):
    return hashlib.sha256(data).hexdigest()


def lookup(db,key):
    row=db.execute("SELECT value FROM blobs WHERE key=?",(key,)).fetchone()
    return row[0] if row else None


def store(db,key,value):
    db.execute("INSERT OR REPLACE INTO blobs(key,value) VALUES(?,?)",(key,value))


@contextmanager
def database(path,read_only=False):
    db=sqlite3.connect(path.resolve().as_uri()+"?mode=ro",uri=True) if read_only else sqlite3.connect(path)
    try:
        with db:
            yield db
    finally:
        db.close()


def opened(path):
    return database(path,True)


def land_hash(seed,x,y):
    h=(seed^(x*0x9e3779b9)^(y*0x85ebca6b))&0xffffffff
    h=((h^(h>>16))*0x7feb352d)&0xffffffff
    h=((h^(h>>15))*0x846ca68b)&0xffffffff
    return h^(h>>16)


class Reader:
    def __init__(self,data,pos=0):
        self.data=data
        self.pos=pos

    def take(self,n):
        if n<0 or self.pos+n>len(self.data):
            raise ValueError("Truncated production character record")
        start=self.pos
        self.pos+=n
        return self.data[start:self.pos]

    def integer(self):
        return struct.unpack("<i",self.take(4))[0]

    def count(self,maximum):
        n=self.integer()
        if not 0<=n<=maximum:
            raise ValueError("Unsupported count in production character record")
        return n

    def string(self):
        return self.take(self.count(4096)).decode("utf-8")


def character_layout(data):
    # Serializer::saveCreature, x86 Item, ItemStack and CharacterStyle. Stored
    # fields are individually written; the 13 equipment records use native padding.
    reader=Reader(data)
    if reader.integer()!=1:
        raise ValueError("Expected character serializer version 1")
    reader.take(EQUIP-4)
    gear=[reader.take(ITEM) for _ in range(13)]
    name=reader.string()
    if len(name.encode())>=16:
        raise ValueError("Unsupported native name")
    reader.take(20)
    for _ in range(reader.count(64)):
        reader.take(reader.count(65536)*(4+ITEM))
    reader.take(8)
    reader.take(reader.count(65536)*ITEM)
    positions={}
    for _ in range(reader.count(2048)):
        seed=reader.integer()
        world=reader.string()
        positions[(seed,world)]=reader.pos
        reader.take(24)
    last_seed=reader.integer()
    last_world=reader.string()
    reader.take(4)
    skills=reader.integer()
    if skills!=11:
        raise ValueError("Expected the 11-skill native character layout")
    reader.take(4*skills)
    if reader.integer()!=0x31534157:
        raise ValueError("Expected an actual Nova atlas trailer")
    for _ in range(reader.count(4096)):
        reader.integer(); reader.string(); reader.take(16)
        reader.take(reader.count(2000000)*13)
    trailer=reader.pos
    if reader.pos==len(data):
        return name,gear,positions,(last_seed,last_world),trailer,[]
    if reader.integer()!=0x31444e4c:
        raise ValueError("Expected an actual living-world exploration trailer")
    lands=[struct.unpack("<ii",reader.take(8)) for _ in range(reader.count(125))]
    if reader.pos<len(data):
        if reader.integer() not in (0x31565241,0x32565241):
            raise ValueError("Unrecognized character extension after exploration data")
        checked=[reader.integer() for _ in range(reader.count(len(positions)))]
        if checked!=sorted(set(checked)) or any(i<0 or i>=len(positions) for i in checked):
            raise ValueError("Invalid legacy arrival migration indices")
    if reader.pos<len(data):
        minimum=(25,17,70,30,420,18,48)
        if reader.integer()!=0x31485346 or reader.integer()!=len(minimum):
            raise ValueError("Unrecognized personal angling record")
        lengths=struct.unpack("<7H",reader.take(14))
        if any(n and not low<=n<2*low for n,low in zip(lengths,minimum)):
            raise ValueError("Invalid personal angling record lengths")
    if reader.pos!=len(data):
        raise ValueError("Unrecognized data after the character records")
    return name,gear,positions,(last_seed,last_world),trailer,lands


def chart_regions(map_db,seed,credential):
    """The selected solo traveler's regions, using the same stamped migration decision as the client."""
    has_scopes=map_db.execute("SELECT 1 FROM blobs WHERE key GLOB 'nova/charts/v1/*/*/*/legacy' LIMIT 1").fetchone()
    scope=None
    if credential and len(credential)==32 and all(c in b"0123456789abcdef" for c in credential):
        scope=f"nova/charts/v1/{credential.decode('ascii')}/{seed}/local/"
    records={}
    if not has_scopes or (scope and lookup(map_db,scope+"legacy")==b"\x01"):
        records.update(map_db.execute("SELECT key,value FROM blobs WHERE key GLOB 'reg[0-9]*_[0-9]*'"))
    if scope:
        for key,data in map_db.execute("SELECT key,value FROM blobs WHERE key GLOB ?",(scope+"reg[0-9]*_[0-9]*",)):
            records[key[len(scope):]]=data
    return records


def map_towns(regions,generation):
    records={}
    depth_bands={180.:(3,3,12),300.:(4,4,15),400.:(6,4,25),704.:(10,5,36)}
    for key,data in regions.items():
        if len(data)!=4+4096*14+64*RECORD.size:
            continue
        for row in range(64):
            kind,style,seed,level,rarity,h,rx,ry,radius=RECORD.unpack_from(data,len(data)-64*RECORD.size+row*RECORD.size)
            if kind!=1 or radius not in depth_bands or not math.isfinite(h) or h<0:
                continue
            cx,cy=rx//FIXED,ry//FIXED
            if cx%2048!=1152 or cy%2048!=1152:
                continue
            minimum,choices,span=depth_bands[radius]
            footprint_seed=seed if radius==300. else generation
            floors=minimum+(land_hash(footprint_seed,cx//256,cy//256)%span)*choices//span
            records[(cx,cy)]=dict(x=cx,y=cy,grade=max(10,int(h)),height=h,radius=int(radius),
                floors=floors,level=level,record=key,map_record_index=row)
    return records


def observed_workshops(towns,seed,world,sessions):
    """Recover current tower grades from stationed underground provisioners seen by a real client."""
    found={}
    for session in sessions:
        travel=session/"travel.tsv"
        actors=session/"travel.tsv.actors.tsv"
        with travel.open(encoding="utf-8",newline="") as stream:
            origins={row["tick_ms"]:(float(row["x"]),float(row["y"])) for row in csv.DictReader(stream,delimiter="\t")
                     if row["world"]==world and row["seed"]==str(seed)}
        accepted=False
        with actors.open(encoding="utf-8",newline="") as stream:
            for row in csv.DictReader(stream,delimiter="\t"):
                if row["kind"]!="actor" or row["name_or_type"]!="Provisioner" or row["hostility"]!="3" or float(row["hp"])<=0:
                    continue
                origin=origins.get(row["tick_ms"])
                if origin is None or not row.get("sole_z"):continue
                px=origin[0]+float(row["dx"]);py=origin[1]+float(row["dy"]);sole=float(row["sole_z"])
                # Town centers occupy a fixed spot in each native 2048-block land.
                cx=int(px//2048)*2048+1152;cy=int(py//2048)*2048+1152
                town=towns.get((cx,cy))
                if not town or abs(py-(cy+19))>.65:continue
                floor=round((town["grade"]-35-sole)/36)
                sign=-1 if floor%2 else 1
                if not 0<=floor<town["floors"] or abs(px-(cx-sign*22+.5))>.65:continue
                measured=round(sole)+35+36*floor
                if abs(sole-round(sole))>.05 or abs(measured-town["grade"])>12:continue
                if (cx,cy) in found and found[cx,cy]["grade"]!=measured:
                    raise ValueError(f"Conflicting observed town grades for {(cx,cy)}")
                if (cx,cy) not in found:
                    found[cx,cy]={"grade":measured,"map_grade":town["grade"],"witness":"Provisioner",
                        "floor":floor+1,"world":world,"seed":seed,"session":str(session.resolve()),
                        "tick_ms":int(row["tick_ms"]),"sole_z":sole}
                accepted=True
        if not accepted:
            raise ValueError(f"No settled provisioner matched this world and the captured town records in {session}")
    return found


def add_cap(lands,seed,level):
    before=set(lands); selected=set(lands)
    # Keys follow GameController's actual land.x*8192+land.y encoding.
    required=(max(0,level-6)+3)//4
    sx,sy=START[0]//2048,START[1]//2048
    for dx in range(1,126):
        if len(selected)>=required:
            break
        selected.add((seed,(sx+dx)*8192+sy))
    if len(selected)<required or len(selected)>125:
        raise ValueError("Level exceeds the supported exploration ledger")
    return sorted(selected),sorted(selected-before)


def outfit(data,gear,level):
    changed=[]
    cls=data[52]
    if cls not in (1,2,3,4,5):
        raise ValueError("Unsupported character class for the staged loadout")
    cloth={1:1,2:26,3:25,4:27,5:1}[cls]
    for slot in (1,2,3,4,5,6,7,8,9,10):
        old=gear[slot]
        cat=old[0]
        if not cat and slot==6:
            continue
        item=bytearray(old)
        if not cat:
            category={1:8,2:4,3:6,4:5,5:7,7:3,8:9,9:9,10:24}[slot]
            subtype={1:15,2:6,3:10,4:3,5:2}[cls] if slot==7 else 0
            material=(1 if slot==10 else 12 if slot in (1,8,9) else cloth)
            item=bytearray(ITEM)
            item[0],item[1],item[13]=category,subtype,material
        # Keep existing typed weapons, modifiers, materials, adaptations, spirit
        # arrays and lamp. Production Item offsets change only rarity and rank.
        item[12]=3
        struct.pack_into("<h",item,16,level if slot!=10 else 1)
        data[EQUIP+slot*ITEM:EQUIP+(slot+1)*ITEM]=item
        changed.append({"slot":NAMES[slot],"category":item[0],"id":item[1],"material":item[13],
            "level":struct.unpack_from("<h",item,16)[0],"rarity":3,"source":"captured equipment" if cat else "native equipment category"})
    return changed


def rank_life_potions(data,level):
    reader=Reader(data)
    reader.take(EQUIP+13*ITEM)
    reader.string()
    reader.take(20)
    changed=[]
    for tab in range(reader.count(64)):
        for entry in range(reader.count(65536)):
            quantity=reader.integer()
            start=reader.pos
            item=reader.take(ITEM)
            if item[:2]==bytes((1,1)) and quantity>0:
                previous=struct.unpack_from("<h",item,16)[0]
                struct.pack_into("<h",data,start+16,level)
                changed.append(dict(tab=tab,entry=entry,count=quantity,old_level=previous,new_level=level))
    return changed


def character(raw,seed,world,point,level,matched=False):
    data=bytearray(raw)
    name,gear,places,last,trailer,lands=character_layout(data)
    if (seed,world) not in places or last!=(seed,world):
        raise ValueError("A character actually saved in the specified disposable world is required")
    target=struct.pack("<3q",*(round(v*FIXED) for v in point))
    data[4:28]=target
    index=places[(seed,world)]
    data[index:index+24]=target
    before=struct.unpack_from("<fii",data,40)
    struct.pack_into("<fii",data,40,1000000.,0,level)
    equip=outfit(data,gear,level)
    supplies=rank_life_potions(data,level) if matched else []
    rewritten,added=add_cap(lands,seed,level)
    data[trailer:trailer+8+8*len(lands)]=struct.pack("<Ii",0x31444e4c,len(rewritten))+b"".join(struct.pack("<ii",*entry) for entry in rewritten)
    verify=character_layout(data)
    assert len(verify[-1])==len(rewritten) and verify[0]==name and verify[3]==last
    return bytes(data),dict(name=name,original_hp_xp_level=before,level=level,cap=6+4*len(rewritten),
        added_region_receipts=added,position_blocks=point,gear=equip,ranked_life_potions=supplies,
        hp="Native world update clamps the staged full-heal value to this loadout's maxHP on entry.")


def main(source,dest,world,index,late_level,match_scar=False,town_sessions=()):
    if match_scar and town_sessions:
        raise ValueError("Town sessions apply to the town checkpoint bundle; the matched Scar bundle has no town stages")
    if dest.exists() or source==dest or source in dest.parents or dest in source.parents:
        raise ValueError("Use a new output directory outside the captured Save directory")
    if not world or world!=Path(world).name or any(c in world for c in '\\/:*?"<>|'):
        raise ValueError("Use a plain world name")
    snapshots=("characters.db","worlds.db","world_"+world+".db","map_"+world+".db")
    dest.parent.mkdir(parents=True,exist_ok=True)
    with tempfile.TemporaryDirectory(prefix=".qa-expedition-",dir=dest.parent) as temp:
        root=Path(temp); originals=root/"pristine";originals.mkdir()
        for name in snapshots:
            with opened(source/name) as src, database(originals/name) as copy:
                src.backup(copy)
        with opened(originals/"worlds.db") as db:
            pairs=[]
            for key,blob in db.execute("SELECT key,value FROM blobs"):
                if key.isdecimal():
                    reader=Reader(blob);title=reader.string();seed=reader.integer()
                    if title==world:pairs.append(seed)
            if len(pairs)!=1:raise ValueError("Specified world is missing or ambiguous")
            seed=pairs[0]
        with opened(originals/"characters.db") as db:
            packed=lookup(db,str(index));seal=lookup(db,"nova/wollay-home/owner/"+str(index))
            chart_owner=lookup(db,"nova/wollay-quests/traveler/"+str(index))
            if not packed or not seal or len(seal)!=16 or not any(seal):
                raise ValueError("Missing captured character or game-issued owner identity")
            raw=zlib.decompress(packed)
        with opened(originals/snapshots[2]) as db:
            if lookup(db,"nova/living-world/layout")!=b"\x04":raise ValueError("Fresh living geography (layout 4) is required")
        gen=((seed*214013+2531011)>>16)&32767
        crown_key=land_hash(gen,791,187);court=38+crown_key%19
        if match_scar:
            # The native basin enemy builder sets regular and guardian rank to 80 plus depth.
            stages=[(f"scar-{d}-matched",None,d,80+d) for d in (100,300)]
        else:
            with opened(originals/snapshots[3]) as db:towns=map_towns(chart_regions(db,seed,chart_owner),gen)
            if START not in towns:raise ValueError("Visit and save the starter town to record its actual terrain")
            starter=towns[START]
            choices=[t for t in towns.values() if t["floors"]>=10]
            if not choices:raise ValueError("The captured map contains no surveyed deep regional town")
            deep=min(choices,key=lambda t:(-t["floors"],(START[0]-t["x"])**2+(START[1]-t["y"])**2))
            stages=[("town-first",starter,1,None),("town-middle",deep,(deep["floors"]+1)//2,None),("town-final",deep,deep["floors"],None)]
            stages.extend(("scar-"+str(d),None,d,late_level) for d in SCAR_FLOORS)
        witnesses=observed_workshops(towns,seed,world,town_sessions) if town_sessions else {}
        output=root/"bundle";output.mkdir()
        manifest={"disposable_source":str(source),"world":world,"seed":seed,"generation_seed":gen,"character_index":index,
            "original_character_sha256":digest(raw),"source_database_snapshots":{n:digest((originals/n).read_bytes()) for n in snapshots},"scenarios":{}}
        for label,town,d,level in stages:
            sub=output/label/"Save";sub.mkdir(parents=True)
            for name in snapshots:shutil.copyfile(originals/name,sub/name)
            rows={};removed=[]
            if town:
                f=d-1;cx,cy=town["x"],town["y"];sign=-1 if f%2 else 1
                witness=witnesses.get((cx,cy))
                grade=witness["grade"] if witness else town["grade"]
                point=(cx-49*sign+.5,cy+36.5,grade-36-36*f+2.2)
                level=max(6,town["level"]+3*f+2)
                ledger=f"nova/town-depths/v1/{cx}/{cy}"
                rows[ledger]=struct.pack("<iii",1,(1<<f)-1,0)
                if d==town["floors"]:removed.append(f"nova/town-depths/cache/{cx}/{cy}")
                detail={"town":town,"floor":d,"observed_grade":witness,"relative_landing":[-49,36],"target_prior_clears":f,
                  "next":"Walk from the dry arrival pad to the guardian, kill it and inspect the physical gate or final treasury."}
            else:
                point=(MID-2+.5,MID+.5,court-7+2.2)
                rows["nova/living-world/scar/"+seal.hex()]=SCAR.pack(0x53430101,0,0,0,0,d,d,0,0)
                removed.append("nova/scar/guardian/"+str(d))
                slotx=1024+((crown_key>>12)&15)*64+8*((d-1)%512)
                sloty=1536+((crown_key>>20)&15)*64+8*((d-1)//512)
                detail={"floor":d,"native_destination_zone":[slotx,sloty],"native_basin_arrival_xy":[slotx*256+55,sloty*256+170],
                    "opponent_level":80+d,"matched_rank":match_scar,
                    "next":"Use the winding-lift lever beside the character. Native landing() streams the target zone and resolves its underground elevation. Approach the live guardian and earn the passage."}
            data,who=character(raw,seed,world,point,level,matched=match_scar)
            if match_scar:
                (output/(label+".bin")).write_bytes(data)
            with database(sub/snapshots[0]) as db:
                store(db,str(index),zlib.compress(data))
                assert zlib.decompress(lookup(db,str(index)))==data
            with database(sub/snapshots[2]) as db:
                for k,v in rows.items():store(db,k,v)
                for k in removed:db.execute("DELETE FROM blobs WHERE key=?",(k,))
                assert all(lookup(db,k)==v for k,v in rows.items()) and all(lookup(db,k) is None for k in removed)
            manifest["scenarios"][label]={**detail,"character":who,"character_sha256":digest(data),
                "world_ledger_updates":{k:v.hex() for k,v in rows.items()},"reset_rows":removed}
        (output/"manifest.json").write_text(json.dumps(manifest,indent=2)+"\n",encoding="utf-8")
        output.rename(dest)
    return manifest


if __name__=="__main__":
    p=argparse.ArgumentParser(description=__doc__)
    p.add_argument("--source",type=Path,required=True,help="Read-only captured disposable Save folder")
    p.add_argument("--output",type=Path,required=True,help="New output folder, separate from the game")
    p.add_argument("--world",required=True)
    p.add_argument("--character",type=int,default=0)
    p.add_argument("--late-level",type=int,default=100)
    p.add_argument("--match-scar",action="store_true",help="Create separate floor-100 and floor-300 saves at the native opponents' rank")
    p.add_argument("--town-session",type=Path,action="append",default=[],help="Live field record directory with a stationary provisioner and recorded sole elevation")
    a=p.parse_args()
    if not 80<=a.late_level<=506:p.error("Late level must be between 80 and 506")
    receipt=main(a.source.resolve(),a.output.resolve(),a.world,a.character,a.late_level,a.match_scar,a.town_session)
    print(f"Staged {len(receipt['scenarios'])} independent saves. Manifest: {a.output / 'manifest.json'}")
