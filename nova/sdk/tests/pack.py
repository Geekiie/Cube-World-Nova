"""Validate the shipped examples, dependency resolution, diagnostics and package identity."""
import argparse
import json
import re
import shutil
import subprocess
import tempfile
from pathlib import Path

p = argparse.ArgumentParser()
p.add_argument("game",type=Path)
p.add_argument("--package",type=Path,default=Path(__file__).resolve().parents[2]/"package")
args = p.parse_args()
with tempfile.TemporaryDirectory(prefix="nova-pack-") as t:
    root=Path(t)
    for f in args.game.iterdir():
        if f.is_file() and f.suffix.lower() in {".dat",".db",".plx",".bmp",".dll"}: shutil.copy2(f,root/f.name)
    for f in args.package.iterdir():
        if f.is_file(): shutil.copy2(f,root/f.name)
    mods=root/"mods"
    shutil.copytree(args.package/"nova/examples",mods)
    def check(success,expected):
        proc=subprocess.run([root/"Cube World Mod Launcher.exe","--check"],capture_output=True,text=True,timeout=45)
        output=proc.stdout+proc.stderr
        assert (proc.returncode==0)==success and expected in output,output
        return output
    def package_id():
        return re.search(r"Nova pack ([0-9a-f]{64})",check(True,"Validated client and dedicated server."))[1]
    digest=package_id()
    state=root/"nova/state/server/lantern-vale/config.txt"
    state.write_text("runtime data")
    assert package_id()==digest
    dep=mods/"a-dependent"
    dep.mkdir()
    manifest=dict(id="a-dependent",version="1",api=1,requires={"lantern-vale":"1.0.0"})
    def save(): (dep/"mod.json").write_text(json.dumps(manifest))
    save()
    (dep/"main.lua").write_text('assert(nova.ids.RaceGoblinMale==4 and nova.ids.BlockBuilding==6)')
    result=check(True,"Validated")
    assert result.index("  lantern-vale ")<result.index("  a-dependent ")
    manifest["requires"]={"missing":"*"}; save(); check(False,"requires missing")
    manifest["requires"]={"lantern-vale":"9"}; save(); check(False,"requires lantern-vale 9")
    manifest["requires"]={"a-dependent":"*"}; save(); check(False,"Dependency cycle")
    manifest["requires"]={}; manifest["api"]=2; save(); check(False,"expected api 1")
    manifest["api"]=1; save()
    (dep/"main.lua").write_text('nova.on("not.an.event",function() end)')
    check(False,"Unknown Nova event")
    (dep/"main.lua").write_text('nova.on("ready",function() error("intentional test") end)')
    check(False,"intentional test")
    print("PASS: shipped examples loaded on both hosts. Dependency order, missing dependencies, API versions, callback diagnostics and mutable-state exclusion validated.")
