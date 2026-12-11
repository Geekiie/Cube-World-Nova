"""Run the real legacy world and character serializers against disposable 2.1.1 and R12 saves.

Use the x86 Visual Studio environment and an already-built release containing patch 92.
--plan accepts the launcher's text plan for the same mod pack. The program links the
existing dedicated engine objects and starts at the fixture's wmain. It never opens a
socket, starts the dedicated server loop or creates a window.
"""
import argparse
import os
from pathlib import Path
import re
import shutil
import subprocess
import tempfile


def arguments(value):
    return [s.replace('"','') for s in re.findall(r'(?:[^ "\n]+|"[^"]*")+',value)]


def check(build,install,baseline,intermediate,plan,work):
    assert all(p.is_dir() for p in (build,install,baseline,intermediate))
    run=work/"runtime"
    run.mkdir()
    for file in list(install.glob("data?.db"))+list(install.glob("*.dll")):
        shutil.copy2(file,run/file.name)
    shutil.copytree(install/"mods",run/"mods")
    (run/"nova").mkdir()
    for name in ("api.lua","ids.lua"):
        shutil.copy2(install/"nova"/name,run/"nova"/name)
    (run/"Save").mkdir()
    for name in ("world_alder.db","characters.db"):
        shutil.copy2(baseline/name,run/"Save"/name)
    shutil.copy2(intermediate/"characters.db",run/"Save/intermediate.db")
    ninja=(build/"build.ninja").read_text()
    rule=re.search(r"^build CMakeFiles.Server.dir.src.server.main.cpp.obj:.*?(?=\n\n)",ninja,re.M|re.S)[0]
    compile_args=[]
    for setting in ("DEFINES","FLAGS","INCLUDES"):
        compile_args+=arguments(re.search(r"^  "+setting+r" = (.+)$",rule,re.M)[1])
    source=Path(__file__).with_name("old_launch.cpp").resolve()
    entry=work/"fixture.obj"
    subprocess.run(["cl.exe","/nologo","/MP1","/c","/Fo"+str(entry),str(source),*compile_args],cwd=build,check=True)
    link=re.search(r"^build NovaServer.exe NovaServer.lib: \S+ (.*?) \|.*?(?=\n\n)",ninja,re.M|re.S)
    objects=link[1].split()+[str(entry)]
    libs=re.search(r"^  LINK_LIBRARIES = (.+)$",link[0],re.M)[1]
    response=work/"link.rsp"
    response.write_text(" ".join('"'+p+'"' for p in objects)+" "+libs)
    exe=run/"NovaServer.exe"
    subprocess.run(["link","/nologo","/INCREMENTAL:NO","/MACHINE:X86","/SUBSYSTEM:CONSOLE",
                    "/ENTRY:wmainCRTStartup","/DEF:CMakeFiles/Server.dir/exports.def","/OUT:"+str(exe),
                    "@"+str(response)],cwd=build,check=True)
    subprocess.run([str(exe)],cwd=run,env={**os.environ,"NOVA_PLAN":str(plan)},check=True)


if __name__=="__main__":
    parser=argparse.ArgumentParser(description=__doc__)
    for name in ("build","install","baseline","intermediate","plan"):
        parser.add_argument("--"+name,type=Path,required=True)
    args=parser.parse_args()
    with tempfile.TemporaryDirectory(prefix="nova-legacy-") as temp:
        check(*(p.resolve() for p in vars(args).values()),Path(temp))
