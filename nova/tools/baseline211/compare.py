"""Isolated 2.1.1 comparison client and disposable natural or staged play sessions."""
import argparse
import csv
import difflib
from datetime import datetime, timezone
import hashlib
import json
import os
from pathlib import Path
import re
import shutil
import sqlite3
import struct
import subprocess
import sys
import tarfile
import zlib

HERE=Path(__file__).resolve().parent
KIT=HERE.parents[1]
ROOT=KIT.parents[1]
BASE=ROOT/".nova-work/baseline-211"
SDK=ROOT/".nova-work/devkit/sdk"
FROZEN=KIT/"work/handoff-211"
SRC=BASE/"compile/integrated/alpha"
CACHE=SRC.parent/"build"
PACK=BASE/"recipe"
INPUT=FROZEN/"recipe/pack.json"
ORIGINAL=FROZEN/"play-baseline"
PUBLIC=BASE/"instrumented"
sys.path.insert(0,str(SDK))
from engine_pack import git_apply, git_command
from identifiers import table
sys.path.insert(0,str(KIT/"tools"))
from stage_expeditions import Reader, EQUIP, ITEM, database

def checksum(data):
    return hashlib.sha256(data).hexdigest()

def stamp(path,value):
    path.write_text(json.dumps(value,indent=2)+"\n",encoding="utf8")

def replace(src,old,new):
    if src.count(old)!=1:
        raise ValueError("Expected a unique original 2.1.1 source site: "+old)
    return src.replace(old,new)

def prepare():
    BASE.mkdir(parents=True,exist_ok=True)
    if not SRC.exists():
        subprocess.run([sys.executable,SDK/"build.py","--alpha",ROOT/"Infinite-Cubes-main/alpha","--pack",INPUT,"--prepare",SRC],check=True)
    marker=BASE/"source-receipt.json"
    previous=json.loads(marker.read_text()) if marker.exists() else {}
    files=["src/main.cpp","src/cube/GameController.cpp"]
    original={}
    normalized=lambda data:data.replace(b"\r\n",b"\n")
    for rel in files:
        original[rel]=normalized((FROZEN/"engine"/rel).read_bytes()).decode()
        observed=normalized((SRC/rel).read_bytes())
        if observed!=original[rel].encode() and checksum(observed)!=previous.get("instrumented",{}).get(rel):
            raise ValueError("Unexpected changes in private source: "+rel)
    compared=0
    for path in (FROZEN/"engine").rglob("*"):
        rel=path.relative_to(FROZEN/"engine")
        if not path.is_file() or ".git" in rel.parts or not (SRC/rel).is_file():continue
        compared+=1
        if rel.as_posix() not in original and normalized(path.read_bytes())!=normalized((SRC/rel).read_bytes()):
            raise ValueError("Clean composition differs: "+str(rel))
    new=dict(original)
    new[files[0]]=replace(new[files[0]],'#include "cube/WollayControls.h"','#include "cube/WollayControls.h"\n#include "cube/BaselineReplay.h"')
    new[files[0]]=replace(new[files[0]],'        frame();','        playtest::sample(*g_game);\n        frame();')
    gc=replace(new[files[1]],'#include "cube/WorldBlocks.h"','#include "cube/WorldBlocks.h"\n#include "cube/BaselineSurvey.h"')
    # Uniquely identify the ordinary update function's pre-existing region lock.
    gc=replace(gc,'    m_world.enterRegions();\n    float radiusSquared','    m_world.enterRegions();\n    baseline211::frame(*this,milliseconds);\n    float radiusSquared')
    for delta,kind,item in [
        ("+= item.price()","sale-bag","item"),("+= hovered->price()","sale-equipped","*hovered"),
        ("-= it->item.price()","buy-back","it->item"),("-= offer->price()","purchase","*offer")]:
        anchor="m_player->m_inventory.m_copperBalance "+delta+";"
        match=re.search(r"(?m)^( +)"+re.escape(anchor),gc)
        if not match:raise ValueError(anchor)
        gc=replace(gc,anchor,anchor+"\n"+match[1]+f'baseline211::trade(*this,"{kind}",{item});')
    gc=replace(gc,"                creature->m_inventory.add(it->item);",
        "                creature->m_inventory.add(it->item);\n"
        '                baseline211::itemEvent(*this,"pickup",int(it->item.category),int(it->item.id),it->item.modifier,0,false);')
    gc=replace(gc,"        if (e.reply==angling::CatchReceipt) {",
        "        if (e.reply==angling::CatchReceipt) {\n"
        '            baseline211::itemEvent(*this,"landed-fish",ItemCategoryMaterial,e.layer,unsigned(e.deepest),0,false);')
    new[files[1]]=gc
    for header in ("BaselineReplay.h","BaselineSurvey.h","CottageStudy.h"):
        rel="include/cube/"+header
        new[rel]=(HERE/header).read_text(encoding="utf8")
        original[rel]=""
    diff=[]
    for rel,data in new.items():
        diff+=list(difflib.unified_diff(original[rel].splitlines(True),data.splitlines(True),
            fromfile="a/"+rel if original[rel] else "/dev/null",tofile="b/"+rel))
    shutil.copytree(INPUT.parent,PACK,dirs_exist_ok=True)
    patch=PACK/"patches/qa211/01-passive-capture.patch"
    patch.parent.mkdir(exist_ok=True)
    patch.write_bytes("".join(diff).encode())
    doc=json.loads(INPUT.read_text(encoding="utf-8-sig"))
    doc["mods"].append({"id":"qa211-capture","patches":[patch.relative_to(PACK).as_posix()]})
    stamp(PACK/"pack.json",doc)
    import tempfile
    with tempfile.TemporaryDirectory(dir=BASE) as temp:
        stage=Path(temp)
        for rel,data in original.items():
            if data:
                (stage/rel).parent.mkdir(parents=True,exist_ok=True)
                (stage/rel).write_bytes(data.encode())
        git_apply(stage,patch,"qa211-capture",{})
        for rel,data in new.items():
            if (stage/rel).read_bytes()!=data.encode():raise ValueError("Patch result mismatch "+rel)
            dst=SRC/rel
            if not dst.exists() or dst.read_bytes()!=data.encode():
                dst.write_bytes(data.encode())
    stamp(marker,{"baseline_pack":str(INPUT),"baseline_sha256":checksum(INPUT.read_bytes()),"pristine_compared":compared,
        "qa_patch_sha256":checksum(patch.read_bytes()),"instrumented":{rel:checksum(data.encode()) for rel,data in new.items()},
        "held_input_api":"Original controls::sample and handleKeyDown/Up/MouseMove","gameplay_files_changed":[],
        "native_client_hooks":["opt-in passive cottage and backpack observation, original pointer handlers","per-frame held input","region-locked passive frame and terrain observation","native landed-fish receipt","accepted inventory pickup","four completed native vendor transaction branches"]})
    print("Prepared isolated 2.1.1 source. Matched",compared,"preserved baseline files.",flush=True)

def build():
    prepare()
    with (BASE/"build.log").open("wb") as log:
        child=subprocess.Popen([os.environ["COMSPEC"],"/d","/c","call",str(HERE/"build.cmd")],
            creationflags=subprocess.BELOW_NORMAL_PRIORITY_CLASS|subprocess.CREATE_NO_WINDOW,stdout=log,stderr=subprocess.STDOUT)
        print("Building only isolated 2.1.1 client, PID",child.pid,BASE/"build.log",flush=True)
        return child.wait()

def build_native():
    if os.environ.get("VSCMD_ARG_TGT_ARCH")!="x86" or os.environ.get("CMAKE_BUILD_PARALLEL_LEVEL")!="1":
        raise ValueError("Use compare.py build for the serial x86 build")
    for name,digest in [("lua-5.4.8","4f18ddae154e793e46eeab727c59ef1c0c0c2b744e7b94219710d76f530629ae"),
                         ("zlib-1.3.1","9a93b2b7dfdac77ceba5a558a580e74667dd6fede4585b91eefb60f03b72df23")]:
        archive=SDK/"vendor"/(name+".tar.gz")
        if checksum(archive.read_bytes())!=digest:raise ValueError("Unexpected dependency archive "+name)
        if not (SRC.parent/name).exists():
            with tarfile.open(archive) as bundle:bundle.extractall(SRC.parent,filter="data")
    CACHE.mkdir(parents=True,exist_ok=True)
    ids=('#pragma once\nstatic const char NovaIds[] = R"nova('+table(SRC/"include/cube")+')nova";\n').encode()
    if not (CACHE/"NovaIds.h").exists() or (CACHE/"NovaIds.h").read_bytes()!=ids:(CACHE/"NovaIds.h").write_bytes(ids)
    subprocess.run(["lib","/nologo","/machine:x86","/def:"+str(SRC/"nova-engine/freeimage.def"),"/out:"+str(CACHE/"FreeImage.lib")],check=True)
    subprocess.run(["cmake","-S",SRC,"-B",CACHE,"-G","Ninja","-DCMAKE_BUILD_TYPE=Release",
        "-DCMAKE_MSVC_RUNTIME_LIBRARY=MultiThreadedDLL","-DREBUILD_SHADERS=OFF","-DCMAKE_POLICY_VERSION_MINIMUM=3.5",
        "-DFETCHCONTENT_SOURCE_DIR_ZLIB_SOURCE="+(SRC.parent/"zlib-1.3.1").as_posix(),
        "-DNOVA_ENGINE="+(SRC/"nova-engine").as_posix(),"-DNOVA_LUA="+(SRC.parent/"lua-5.4.8").as_posix()],check=True)
    subprocess.run(["cmake","--build",CACHE,"--target","Cube","--parallel","1"],check=True)
    PUBLIC.mkdir(exist_ok=True)
    shutil.copy2(CACHE/"NovaCube.exe",PUBLIC/"NovaCube.exe")
    stamp(PUBLIC/"receipt.json",{"comparison_only":True,"old_client_sha256":checksum((ORIGINAL/"NovaCube.exe").read_bytes()),
        "instrumented_client_sha256":checksum((PUBLIC/"NovaCube.exe").read_bytes()),"source":json.loads((BASE/"source-receipt.json").read_text())})

def identifier(tag):
    if not re.fullmatch(r"[a-zA-Z0-9_-]{1,64}",tag):raise ValueError("Use a plain run identifier")
    return tag

def pick(source,scan,row,index,dest):
    with (scan/"roads.tsv").open(newline="",encoding="utf8") as file:roads=list(csv.DictReader(file,delimiter="\t"))
    if row<1 or row>len(roads):raise ValueError("Choose a data row numbered from one in roads.tsv")
    road=roads[row-1];world=road["world"];seed=int(road["seed"])
    db_path=dest/"characters.db"
    with database(db_path) as db:
        found=db.execute("SELECT value FROM blobs WHERE key=?",(str(index),)).fetchone()
        if not found:raise ValueError("No such saved character index")
        raw=bytearray(zlib.decompress(found[0])); old=bytes(raw); rd=Reader(raw)
        if rd.integer()!=1:raise ValueError("Unknown character serializer")
        rd.take(EQUIP-4+13*ITEM);name=rd.string();rd.take(20)
        for _ in range(rd.count(64)):rd.take(rd.count(65536)*(4+ITEM))
        rd.take(8);rd.take(rd.count(65536)*ITEM);at=None
        for _ in range(rd.count(2048)):
            saved_seed=rd.integer();saved_world=rd.string()
            if (seed,world)==(saved_seed,saved_world):at=rd.pos
            rd.take(24)
        if at is None:raise ValueError("Observed road belongs to a different world than the saved character")
        target=[round(float(road[k])*65536) for k in ("x","y","z")]
        original_position=struct.unpack_from("<3q",old,at)
        struct.pack_into("<3q",raw,at,*target)
        assert raw[:at]==old[:at] and raw[at+24:]==old[at+24:]
        db.execute("UPDATE blobs SET value=? WHERE key=?",(zlib.compress(raw),str(index)))
    return {"kind":"staged-road","character":name,"index":index,"survey":str(scan),"data_row":row,"road":road,
            "source_save":str(source),"original_position":[n/65536 for n in original_position],
            "original_character_sha256":checksum(old),"staged_character_sha256":checksum(raw)}

def copy_save(source,dest):
    if not (source/"characters.db").is_file():raise ValueError("Save the source character and exit its game first")
    dest.mkdir()
    for path in source.glob("*.db"):
        with database(path,True) as src,database(dest/path.name) as dst:src.backup(dst)
    for path in source.iterdir():
        if path.is_dir():
            shutil.copytree(path,dest/path.name)
        elif not any(path.name.endswith(suffix) for suffix in (".db",".db-shm",".db-wal",".db-journal")):
            shutil.copy2(path,dest/path.name)

def run(args):
    tag=identifier(args.name); target=BASE/"runs"/tag; records=BASE/"records"/tag
    if target.exists() or records.exists():raise ValueError("Choose an unused comparison run identifier")
    if not (PUBLIC/"receipt.json").is_file():raise ValueError("Build the instrumented comparison client first")
    if bool(args.roads)!=(args.row is not None) or (args.roads and not args.resume):
        raise ValueError("Staging requires --resume, --roads and --row together")
    if args.auto_resume and (not args.resume or args.character!=0):
        raise ValueError("Automatic menu input resumes the first existing saved traveler")
    origin={"kind":"natural-new-character"}
    target.parent.mkdir(parents=True,exist_ok=True)
    def omit(directory,names):
        path=Path(directory)
        if path==ORIGINAL:return [x for x in names if x in {"Save","verification","NovaCube.exe","data1.db","data2.db","data3.db","data4.db"} or x.endswith(".log")]
        if path==ORIGINAL/"nova":return [x for x in names if x in {"state","logs"}]
        return []
    shutil.copytree(ORIGINAL,target,ignore=omit)
    for name in ("data1.db","data2.db","data3.db","data4.db"):
        shutil.copyfile(ROOT/"Vanilla Cube World"/name,target/name)
    shutil.copy2(PUBLIC/"NovaCube.exe",target/"NovaCube.exe")
    if args.resume:
        parent=identifier(args.resume)
        source=BASE/"runs"/parent/"Save"
        prev=json.loads((BASE/"records"/parent/"session.json").read_text())
        copy_save(source,target/"Save")
        for path in source.parent.glob("*.cfg"):
            shutil.copy2(path,target/path.name)
        state=source.parent/"nova/state"
        if state.is_dir():shutil.copytree(state,target/"nova/state",dirs_exist_ok=True)
        origin={"kind":"continued","source_run":parent,"source_origin":prev["origin"]}
        if args.roads:
            scan=BASE/"records"/identifier(args.roads)
            if not json.loads((scan/"session.json").read_text())["road_survey"] and not (args.cottage_study and (scan/"located-deed.json").is_file()):raise ValueError("Expected a road survey or a physically surveyed cottage deed")
            origin=pick(source,scan,args.row,args.character,target/"Save")
    records.mkdir(parents=True)
    stamp(records/"session.json",{"instrumented_release":"2.1.1","origin":origin,"road_survey":bool(args.scan),"run":tag,
        "runtime":str(target),"started_utc":datetime.now(timezone.utc).isoformat(),
        "client_sha256":checksum((target/"NovaCube.exe").read_bytes()),"required_seed":2015})
    env=os.environ.copy()
    for key in ("NOVA_BASELINE_SCAN","NOVA_BASELINE_RESUME","NOVA_WALK_FIXTURE","NOVA_FIELD_SURVEY"):env.pop(key,None)
    env.update(NOVA_BASELINE_CAPTURE=str(records),NOVA_PLAYTEST_INPUT=str(records/"input.txt"))
    if args.scan:env["NOVA_BASELINE_SCAN"]="1"
    if args.auto_resume:env["NOVA_BASELINE_RESUME"]="1"
    if args.cottage_study:env["NOVA_COTTAGE_STUDY"]=str(records)
    cmd=[str(target/"Cube World Mod Launcher.exe")]
    with (records/"launcher.log").open("wb") as log:
        child=subprocess.Popen(cmd,cwd=target,env=env,stdout=log,stderr=subprocess.STDOUT,
            creationflags=subprocess.CREATE_NO_WINDOW|subprocess.BELOW_NORMAL_PRIORITY_CLASS)
        (records/"launcher.pid").write_text(str(child.pid))
        print("2.1.1",origin["kind"],records,flush=True)
        status=child.wait()
    (records/"exit.txt").write_text(str(status))
    return status

def main():
    parser=argparse.ArgumentParser(description=__doc__)
    commands=parser.add_subparsers(dest="command",required=True)
    for command in ("prepare","build","build-native"):commands.add_parser(command)
    route=commands.add_parser("run")
    route.add_argument("name");route.add_argument("--scan",action="store_true");route.add_argument("--resume")
    route.add_argument("--auto-resume",action="store_true")
    route.add_argument("--cottage-study",action="store_true")
    route.add_argument("--roads");route.add_argument("--row",type=int);route.add_argument("--character",type=int,default=0)
    args=parser.parse_args()
    if args.command=="prepare":prepare()
    elif args.command=="build":return build()
    elif args.command=="build-native":build_native()
    else:return run(args)

if __name__=="__main__":sys.exit(main())
