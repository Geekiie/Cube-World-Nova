"""Observe the clock rate of a rebuilt engine pack using the dedicated server's native SDK."""
import argparse
import shutil
import subprocess
import time
from pathlib import Path
from server_workspace import server_workspace

p=argparse.ArgumentParser()
p.add_argument("game",type=Path)
p.add_argument("package",type=Path)
p.add_argument("rate",type=int)
args=p.parse_args()
with server_workspace() as root:
    for f in args.game.iterdir():
        if f.is_file() and f.suffix.lower() in {".dat",".db",".plx",".bmp",".dll"}: shutil.copy2(f,root/f.name)
    for f in args.package.iterdir():
        if f.is_file(): shutil.copy2(f,root/f.name)
    mod=root/"mods/test-clock"; mod.mkdir(parents=True)
    source=root/"probe.cpp"
    source.write_text("""
#include <winsock2.h>
#include "cube/World.h"
#include "lua.hpp"
static int clockTime(lua_State* L) {
    auto* world=static_cast<cube::World*>(lua_touserdata(L,1));
    lua_pushinteger(L,world->getTime());
    return 1;
}
extern "C" int luaopen_clock(lua_State* L) {
    lua_pushcfunction(L,clockTime);
    return 1;
}
""")
    subprocess.run([str((args.package/"nova/native/Build-Native.cmd").resolve()),"server",str(source),str(mod/"clock.dll"),"clock"],check=True)
    (mod/"mod.json").write_text('{"id":"test-clock","api":1,"version":"1"}')
    (mod/"main.lua").write_text("""
if nova.side == "server" then
    local clockTime=require("clock")
    local last,dt
    local done=false
    nova.on("world.tick",function(e)
        local now=clockTime(e.world)
        if not done and last and dt>0 and now>last then
            assert(now-last == dt*RATE)
            nova.log("CUSTOM CLOCK VERIFIED")
            done=true
        end
        last,dt=now,e.value
    end)
end
""".replace("RATE",str(args.rate)))
    with (root/"output.txt").open("w") as out:
        server=subprocess.Popen([root/"Cube World Mod Launcher.exe","--server"],stdin=subprocess.PIPE,stdout=out,stderr=out)
        try:
            deadline=time.monotonic()+45
            while "CUSTOM CLOCK VERIFIED" not in (root/"output.txt").read_text(errors="replace"):
                if server.poll() is not None or time.monotonic()>deadline: raise RuntimeError((root/"output.txt").read_text(errors="replace"))
                time.sleep(.2)
        finally:
            if server.poll() is None:
                server.stdin.write(b"q\n"); server.stdin.flush()
            if server.wait(30)!=0: raise RuntimeError("Server failed")
    print("PASS: server native plugin observed the engine pack clock rate of",args.rate)
