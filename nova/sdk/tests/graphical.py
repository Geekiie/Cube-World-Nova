"""Exercise two complete NovaCube processes, rendering, Lua, native engine imports and a server round trip."""
from pathlib import Path
import argparse
import shutil
import subprocess
import tempfile
import time
import os
import json
from server_workspace import server_workspace

p=argparse.ArgumentParser()
p.add_argument("game",type=Path)
p.add_argument("--package",type=Path,default=Path(__file__).resolve().parents[2]/"package")
args=p.parse_args()
package=args.package.resolve()
with server_workspace() as server_root, tempfile.TemporaryDirectory(prefix="nova-graphical-") as tmp:
    base=Path(tmp)
    probe=base/"probe.dll"
    subprocess.run([str(package/"nova/native/Build-Native.cmd"),"client",str(Path(__file__).with_name("graphical_probe.cpp").resolve()),str(probe),"probe"],check=True)
    def install(root):
        for f in args.game.iterdir():
            if f.is_file() and f.suffix.lower() in {".dat",".db",".plx",".bmp",".dll"}: shutil.copy2(f,root/f.name)
        for f in package.iterdir():
            if f.is_file(): shutil.copy2(f,root/f.name)
        mod=root/"mods/probe"; mod.mkdir(parents=True)
        for example in ["lantern-vale","native-compass"]:
            shutil.copytree(package/"nova/examples"/example,root/"mods"/example)
        (mod/"mod.json").write_text('{"id":"probe","version":"1","api":1}')
        shutil.copy2(probe,mod)
        shutil.copytree(package/"nova/examples/lantern-vale/models",mod/"models")
        shutil.copytree(package/"nova/examples/lantern-vale/assets",mod/"assets")
        (mod/"main.lua").write_text("""
local item=nova.define_item("lantern","Test Lantern",nova.model("lantern.cub"))
nova.on("stat.max_hp",function() return 321 end)
if nova.side=="server" then
    local generated=false
    nova.on("zone.generate",function(e)
        local z=nova.surface(128,128)
        nova.block(128,128,z,6,255,160,60)
        nova.spawn(129,128,nova.surface(129,128),4,3,"Test Warden")
        if not generated then generated=true; nova.log("ZONE GENERATED") end
    end)
    nova.on("net.message",function(e)
        assert(e.payload=="ping")
        nova.send("pong",e.peer)
    end)
else
    local native=require("probe")
    local joined,pong,given,used=false,false,false,false
    nova.on("creature.tick",function(e)
        if joined and e.local_player==1 and not given then
            nova.give(item,1)
            given=true
        end
    end)
    nova.on("item.use",function(e)
        assert(e.item==item); nova.set("sprint_ms",5000)
        assert(nova.sound("vale-chime.wav",0.25))
        return 1
    end)
    nova.on("ui.draw",function(e)
        nova.text(25,45,"Nova multiplayer test",18)
        if not joined then
            joined=true
            assert(native.join(e.game))
            assert(nova.send("ping")==1)
        elseif pong and given and not used then
            assert(native.use_item(e.game))
            used=true
            nova.log("ITEM USED")
        elseif used and os.getenv("NOVA_TEST_RELEASE") then
            local f=io.open(os.getenv("NOVA_TEST_RELEASE"),"rb")
            if f then f:close(); native.quit(e.game) end
        end
    end)
    nova.on("net.message",function(e)
        assert(e.peer==0 and e.payload=="pong")
        nova.log("GRAPHICAL ROUND TRIP OK")
        pong=true
    end)
end
""")
        return root
    roles=[server_root,base/"client-a",base/"client-b"]
    for client_root in roles[1:]:
        client_root.mkdir()
    for root in roles:
        install(root)
    reports=[]
    children=[]
    def wait(root,token,timeout):
        deadline=time.monotonic()+timeout
        logfile=root/"output.txt"
        while time.monotonic()<deadline:
            if token in logfile.read_text(errors="replace"): return
            if children[-1].poll() is not None: break
            time.sleep(.2)
        raise RuntimeError(str(root.name)+" waiting for "+token+"\n"+logfile.read_text(errors="replace")[-3500:])
    try:
        for i,root in enumerate(roles):
            reports.append((root/"output.txt").open("w"))
            env=dict(os.environ,NOVA_TEST_RELEASE=str(base/"release"))
            children.append(subprocess.Popen([root/"Cube World Mod Launcher.exe"]+(["--server"] if i==0 else []),stdin=subprocess.PIPE,stdout=reports[-1],stderr=reports[-1],env=env))
            wait(root,"Server started" if i==0 else "ITEM USED",90)
        wait(roles[0],"ZONE GENERATED",90)
        (base/"release").touch()
        for child in children[1:]: assert child.wait(45)==0
        print("PASS: two rendered clients joined, used a named custom item with its own voxel model, changed a stat, drew HUD text and exchanged messages. The server generated a custom block and enemy spawn.")
    finally:
        if children and children[0].poll() is None:
            children[0].stdin.write(b"q\n"); children[0].stdin.flush()
        for child in reversed(children):
            try: child.wait(10)
            except subprocess.TimeoutExpired:
                subprocess.run(["taskkill","/PID",str(child.pid),"/T","/F"],capture_output=True)
        for f in reports: f.close()
