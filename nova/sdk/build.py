"""Build both modded hosts in a private work directory from the Alpha decompilation."""
import argparse
import hashlib
import os
from pathlib import Path
import shutil
import subprocess
import tarfile
import tempfile
import uuid

from engine_pack import git_command, prepare, read_pack, stage_mods

SDK = Path(__file__).resolve().parent
ROOT = SDK.parent
parser = argparse.ArgumentParser()
parser.add_argument("--alpha", type=Path, default=ROOT.parent / "Infinite-Cubes-main/alpha")
parser.add_argument("--work", type=Path, default=Path(tempfile.gettempdir()) / "CubeNovaSDK-v1")
parser.add_argument("--output", type=Path, help="Output directory. Pack builds default to dist/<pack filename>.")
parser.add_argument("--pack", type=Path, help="Build a named mod pack against clean Alpha source")
parser.add_argument("--prepare", type=Path, help="Stage the integrated source in this empty directory and exit")
parser.add_argument("--record-work", type=Path, help="Keep the fresh native pack build and write its absolute directory here after a successful link")
parser.add_argument("--patch", action="append", type=Path, default=[], help="Apply a unified diff to the Nova-integrated Alpha source; repeat in load order")
parser.add_argument("--shaders", action="store_true", help="Compile changed HLSL using the Windows SDK fxc")
args = parser.parse_args()
if args.record_work:
    if not args.pack or args.prepare:
        parser.error("--record-work requires a native --pack build")
    args.record_work = args.record_work.resolve()
    if args.record_work.exists():
        parser.error("Choose an unused location for the native working directory receipt")
if os.name == "nt" and not args.prepare:
    import ctypes
    from ctypes import wintypes
    kernel = ctypes.WinDLL("kernel32", use_last_error=True)
    kernel.GetCurrentProcess.restype = wintypes.HANDLE
    kernel.SetPriorityClass.argtypes = (wintypes.HANDLE, wintypes.DWORD)
    if not kernel.SetPriorityClass(kernel.GetCurrentProcess(), 0x4000):  # BELOW_NORMAL_PRIORITY_CLASS
        raise ctypes.WinError(ctypes.get_last_error())
    os.environ["CMAKE_BUILD_PARALLEL_LEVEL"] = "1"
    # CL reads _CL_ last, including when a developer prompt has inherited /MP.
    os.environ["_CL_"] = (os.environ.get("_CL_", "") + " /MP1").strip()
args.alpha = args.alpha.resolve()
if not (args.alpha / "src/server/main.cpp").is_file():
    parser.error("Pass --alpha with the Infinite Cubes Alpha source directory.")
pack_name, mods = None, []
installed_recipe = ROOT / "package/nova/engine-pack/pack.json"
if not (args.pack or args.prepare or args.patch) and installed_recipe.is_file():
    args.pack = installed_recipe
if args.pack:
    if args.patch:
        parser.error("Declare the ordered engine patches in the pack file when using --pack.")
    pack_name, mods, pack_shaders = read_pack(args.pack)
    args.shaders = args.shaders or pack_shaders
if args.prepare:
    if args.patch:
        parser.error("Use --pack to include additional patches in a prepared source tree.")
    prepare(args.alpha, args.prepare.resolve(), mods)
    print("Prepared Nova engine source:", args.prepare.resolve())
    raise SystemExit(0)
args.output = (args.output or (ROOT/"dist"/args.pack.stem if args.pack else ROOT/"package")).resolve()
if args.pack:
    if args.output == ROOT/"package" or args.output.is_relative_to(args.alpha):
        parser.error("Use a pack output separate from the SDK template and Alpha source tree.")
    if any((args.output/name).exists() for name in ("Save","data1.db","Cube.exe","options.cfg","server.cfg","nova/state")):
        parser.error("Choose a build output separate from a playable installation or saved world.")
    if args.output.exists() and any(args.output.iterdir()) and not (args.output/"nova/engine-pack/build-sha256.json").is_file():
        parser.error(f"Choose an empty output directory or an earlier pack build: {args.output}")
scratch = None
if args.patch or args.pack:
    args.work.mkdir(parents=True,exist_ok=True)
    if args.record_work:
        args.work = Path(tempfile.mkdtemp(prefix="engine-pack-", dir=args.work)).resolve()
    else:
        scratch = tempfile.TemporaryDirectory(prefix="engine-pack-", dir=args.work)
        args.work = Path(scratch.name)
src = args.work.resolve() / "alpha"
build = src.parent / "build"
src.mkdir(parents=True, exist_ok=True)
if src == args.alpha.resolve() or src.is_relative_to(args.alpha.resolve()):
    parser.error("Use a separate work directory.")

def write(path, body):
    if not path.exists() or path.read_bytes() != body:
        path.parent.mkdir(parents=True, exist_ok=True)
        path.write_bytes(body)

git = git_command()
integration = SDK / "alpha-nova.patch"
modified = [line[6:] for line in integration.read_text(encoding="utf8").splitlines() if line.startswith("--- a/")]
if args.pack:
    prepare(args.alpha, src, mods)
else:
    with tempfile.TemporaryDirectory(prefix="nova-base-") as staging:
        stage = Path(staging)
        for rel in modified:
            write(stage/rel,(args.alpha/rel).read_text(encoding="utf8").encode())
        subprocess.run([git,"-c","core.autocrlf=false","apply","--whitespace=nowarn",integration],cwd=stage,check=True)
        for rel in modified:
            write(src/rel,(stage/rel).read_bytes())
    for path in args.alpha.rglob("*"):
        rel = path.relative_to(args.alpha)
        if not path.is_file() or any(p.startswith((".git", "build")) and p != "builds" for p in rel.parts[:-1]):
            continue
        if rel.as_posix() not in modified:
            write(src / rel, path.read_bytes())

if args.patch:
    for patch in args.patch:
        subprocess.run([git, "-c", "core.autocrlf=false", "apply", "--whitespace=nowarn", str(patch.resolve())],cwd=src,check=True)

for name, checksum in [("lua-5.4.8","4f18ddae154e793e46eeab727c59ef1c0c0c2b744e7b94219710d76f530629ae"),
                       ("zlib-1.3.1","9a93b2b7dfdac77ceba5a558a580e74667dd6fede4585b91eefb60f03b72df23")]:
    archive = SDK / "vendor" / (name + ".tar.gz")
    if hashlib.sha256(archive.read_bytes()).hexdigest() != checksum:
        raise ValueError(f"Bad checksum for {archive}")
    if not (src.parent / name).exists():
        with tarfile.open(archive) as stream:
            stream.extractall(src.parent, filter="data")

engine = src/"nova-engine" if args.pack else SDK/"engine"
build.mkdir(exist_ok=True)
from identifiers import table
ids = table(src/"include/cube")
write(build/"NovaIds.h", ('#pragma once\nstatic const char NovaIds[] = R"nova('+ids+')nova";\n').encode())
subprocess.run(["lib", "/nologo", "/machine:x86", "/def:"+str(engine/"freeimage.def"),
                "/out:"+str(build/"FreeImage.lib")], check=True)
subprocess.run(["cmake","-S",src,"-B",build,"-G","Ninja","-DCMAKE_BUILD_TYPE=Release",
                "-DCMAKE_MSVC_RUNTIME_LIBRARY=MultiThreadedDLL","-DREBUILD_SHADERS="+("ON" if args.shaders else "OFF"),
                "-DCMAKE_POLICY_VERSION_MINIMUM=3.5",
                "-DFETCHCONTENT_SOURCE_DIR_ZLIB_SOURCE="+(src.parent/"zlib-1.3.1").as_posix(),
                "-DNOVA_ENGINE="+engine.as_posix(),"-DNOVA_LUA="+(src.parent/"lua-5.4.8").as_posix()],check=True)
build_command = ["cmake", "--build", build, "--parallel", "1", "--target", "Cube", "Server"]
subprocess.run(build_command, check=True)
out = args.output.resolve()
staged_output = None
if args.pack:
    out.parent.mkdir(parents=True, exist_ok=True)
    staged_output = tempfile.TemporaryDirectory(prefix=".nova-output-", dir=out.parent)
    out = Path(staged_output.name) / "release"
    template = ROOT/"package"
    def skip_generated(folder, entries):
        folder = Path(folder)
        if folder == template:
            return [name for name in entries if name == "mods" or name.endswith((".exe", ".dll"))]
        if folder == template/"nova":
            return ["engine-pack", "state", "logs"]
        if folder == template/"nova/native":
            return [name for name in entries if name != "Build-Native.cmd"]
        return []
    shutil.copytree(template, out, ignore=skip_generated)
elif out != (ROOT / "package").resolve():
    shutil.copytree(ROOT / "package",out,dirs_exist_ok=True)
out.mkdir(parents=True,exist_ok=True)
for name in ["NovaCube.exe","NovaServer.exe","nova-lua.dll"]:
    shutil.copy2(build/name,out/name)
native = out / "nova" / "native"
native.mkdir(parents=True, exist_ok=True)
write(out/"nova"/"ids.lua",ids.encode())
for name in ["NovaCube.lib","NovaServer.lib","nova-lua.lib"]:
    shutil.copy2(build/name,native/name)
for sub in ["include","plasma/include"]:
    shutil.copytree(src/sub,native/sub,dirs_exist_ok=True)
for lib in ["freetype","libogg","libvorbis"]:
    shutil.copytree(src/"thirdparty"/lib/"include",native/"include",dirs_exist_ok=True)
shutil.copy2(src/"platform/XAudio2_7.h",native/"include/XAudio2_7.h")
for header in (src.parent/"lua-5.4.8/src").glob("*.h*"):
    if header.name in ("lua.h","lua.hpp","lauxlib.h","lualib.h","luaconf.h"):
        shutil.copy2(header,native/"include"/header.name)
redist = Path(os.environ["VCToolsRedistDir"]) / "x86"
for dll in ["vcruntime140.dll","msvcp140.dll","msvcp140_atomic_wait.dll","concrt140.dll"]:
    shutil.copy2(next(redist.glob("Microsoft.VC*.CRT/"+dll)),out/dll)
framework = Path(os.environ["WINDIR"]) / "Microsoft.NET/Framework/v4.0.30319/csc.exe"
subprocess.run([framework,"/nologo","/optimize+","/r:System.Web.Extensions.dll",
                "/win32manifest:"+str(SDK/"nova-paths.manifest"),"/out:"+str(out/"Cube World Mod Launcher.exe"),
                str(SDK/"Launcher.cs"),str(SDK/"NovaDisk.cs"),str(SDK/"NovaWorkingDirectory.cs")],check=True)
shutil.copy2(SDK/"Launcher.exe.config",out/"Cube World Mod Launcher.exe.config")
if args.pack:
    stage_mods(out, pack_name, mods, args.shaders)
    destination = args.output
    backup = None
    if destination.exists():
        if any(destination.iterdir()):
            backup = destination.with_name(destination.name+".previous-"+uuid.uuid4().hex[:10])
            destination.rename(backup)
        else:
            destination.rmdir()
    try:
        out.rename(destination)
    except OSError:
        if backup:
            backup.rename(destination)
        raise
    if backup:
        print("Previous pack retained:", backup)
    if args.record_work:
        args.record_work.parent.mkdir(parents=True,exist_ok=True)
        with args.record_work.open("x",encoding="utf8") as receipt:
            receipt.write(str(args.work)+"\n")
    print("Matched client, dedicated server, runtime mods and native SDK:", destination)
