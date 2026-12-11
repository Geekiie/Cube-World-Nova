"""Pack schema, ordered source preparation, and native module compilation."""
import filecmp
import hashlib
import json
import os
from pathlib import Path
import re
import shutil
import subprocess
import tempfile

SDK = Path(__file__).resolve().parent
MOD_ID = re.compile(r"[a-z][a-z0-9._-]{0,63}")
MODULE = re.compile(r"[A-Za-z_][A-Za-z_0-9]*")


def git_command():
    return shutil.which("git") or str(Path(os.environ["ProgramFiles"]) / "Git/cmd/git.exe")


def relative_file(folder, name):
    if not isinstance(name, str):
        raise ValueError(f"Expected a path relative to {folder}")
    path = (folder / name).resolve()
    if not path.is_relative_to(folder) or not path.is_file():
        raise ValueError(f"Missing or misplaced native source: {name}")
    return path


def read_pack(filename):
    filename = filename.resolve()
    doc = json.loads(filename.read_text(encoding="utf-8-sig"))
    if not isinstance(doc, dict) or set(doc) - {"format", "name", "shaders", "mods"}:
        raise ValueError("pack.json fields are format, name, shaders and mods")
    if type(doc.get("format")) is not int or doc["format"] != 1 or not isinstance(doc.get("mods"), list):
        raise ValueError("pack.json requires format 1 and an ordered mods array")
    if not isinstance(doc.get("name"), str) or not doc["name"].strip():
        raise ValueError("Give the pack a name")
    mods, ids = [], set()
    for spec in doc["mods"]:
        if not isinstance(spec, dict) or set(spec) - {"id", "path", "patches", "native"}:
            raise ValueError(f"Invalid pack mod entry: {spec!r}")
        mid = spec.get("id", "")
        if not isinstance(mid, str) or not MOD_ID.fullmatch(mid) or mid in ids:
            raise ValueError(f"Duplicate or invalid mod ID: {mid!r}")
        ids.add(mid)
        runtime = None
        if "path" in spec:
            runtime = (filename.parent / spec["path"]).resolve()
            manifest = json.loads((runtime / "mod.json").read_text(encoding="utf-8-sig"))
            if manifest.get("id") != mid or manifest.get("api") != 1:
                raise ValueError(f"{mid}: runtime mod.json must match its pack ID and Nova API 1")
        patches = spec.get("patches", [])
        if not isinstance(patches, list):
            raise ValueError(f"{mid}: patches must be an ordered array")
        patches = [(filename.parent / p).resolve() for p in patches]
        for patch in patches:
            if not patch.is_file():
                raise ValueError(f"{mid}: missing patch {patch}")
        native = spec.get("native", [])
        if not isinstance(native, list) or (native and not runtime):
            raise ValueError(f"{mid}: native builds require a runtime mod folder")
        names = set()
        for task in native:
            module = task.get("module", "")
            if (not MODULE.fullmatch(module) or module.casefold() in names or
                    task.get("side") not in ("client", "server")):
                raise ValueError(f"{mid}: invalid or duplicate native module {module!r}")
            names.add(module.casefold())
            for source in native_sources(task):
                relative_file(runtime, source)
        if not patches and not runtime:
            raise ValueError(f"{mid}: supply a runtime path or at least one patch")
        mods.append(dict(id=mid, runtime=runtime, patches=patches, native=native))
    if type(doc.get("shaders", False)) is not bool:
        raise ValueError("shaders must be true or false")
    return doc["name"], mods, doc.get("shaders", False)


def native_sources(task):
    allowed = {"side", "source", "sources", "module", "libraries"}
    if set(task) - allowed or ("source" in task) == ("sources" in task):
        raise ValueError(f"Expected source or sources in native build: {task!r}")
    sources = [task["source"]] if "source" in task else task["sources"]
    if not isinstance(sources, list) or not sources:
        raise ValueError("Expected one or more native source files")
    libs = task.get("libraries", [])
    if not isinstance(libs, list) or not all(re.fullmatch(r"[A-Za-z0-9_+-]+\.lib", lib) for lib in libs):
        raise ValueError("libraries must list Windows SDK import library names, such as d3d9.lib")
    return sources


def git_apply(src, patch, owner, touched):
    # Even a caller working inside another Git project must apply paths at the Alpha root.
    env = dict(os.environ, GIT_CEILING_DIRECTORIES=str(src.parent))
    # The prepared source is LF on every machine. Keep the user's global
    # Windows checkout settings from reintroducing CRLF only in patched files.
    cmd = [git_command(), "-c", "core.autocrlf=false", "apply", "--whitespace=nowarn"]
    stats = subprocess.run([*cmd, "--numstat", "-z", str(patch)], cwd=src, env=env,
                           check=True, stdout=subprocess.PIPE).stdout
    files = []
    for entry in stats.decode("utf8").split("\0"):
        if entry:
            path = entry.split("\t", 2)[-1]
            if path:
                files.append(path)
    result = subprocess.run([*cmd, str(patch)], cwd=src, env=env, capture_output=True)
    if result.returncode:
        stderr = result.stderr.decode("utf8", errors="replace").strip()
        failed = [path for path in files if path in stderr] or files
        detail = [f"Patch failed for mod {owner!r}: {patch.name}"]
        for path in failed:
            previous = ", ".join(touched.get(path, ())) or "base source"
            detail.append(f"  {path} (previous edits: {previous})")
        raise ValueError("\n".join([*detail, stderr]))
    for path in files:
        owners = touched.setdefault(path, [])
        if owner not in owners:
            owners.append(owner)


def prepare(alpha, src, mods):
    if src.exists() and any(src.iterdir()):
        raise ValueError(f"Source staging needs an empty directory: {src}")
    if src.is_relative_to(alpha):
        raise ValueError("Place the staged tree outside the original Alpha source")
    ignore = shutil.ignore_patterns(".git", "build", "build-*", "__pycache__")
    shutil.copytree(alpha, src, dirs_exist_ok=True, ignore=ignore)
    shutil.copytree(SDK/"engine", src/"nova-engine")
    # Git applies text hunks to LF lines. Accommodate Windows source archives/checkouts.
    for f in src.rglob("*"):
        if f.suffix.lower() in {".c", ".cpp", ".h", ".hpp", ".hlsl", ".hlsli", ".cmake", ".txt"} and f.is_file():
            data = f.read_bytes()
            if b"\r\n" in data:
                f.write_bytes(data.replace(b"\r\n", b"\n"))
    touched = {}
    git_apply(src, SDK/"alpha-nova.patch", "Nova base", touched)
    for mod in mods:
        for patch in mod["patches"]:
            print(f"Applying {mod['id']} / {patch.name}", flush=True)
            git_apply(src, patch, mod["id"], touched)


def matches_example(source, example, tasks):
    """Compare the inputs, ignoring only the DLLs this recipe regenerates."""
    if not tasks or not example.is_dir():
        return False
    generated = {Path(task["module"]+".dll") for task in tasks}
    def inputs(folder):
        return {p.relative_to(folder) for p in folder.rglob("*") if p.is_file()} - generated
    files = inputs(source)
    return files == inputs(example) and all(
        filecmp.cmp(source/rel, example/rel, shallow=False) for rel in files)


def stage_mods(out, pack_name, mods, shaders=False):
    """Record portable build inputs and compile role DLLs against this output's host libraries."""
    natives = out/"nova/native"
    recipe = out/"nova/engine-pack"
    recipe.mkdir(parents=True)
    (out/"mods").mkdir(exist_ok=True)
    manifest = {"format": 1, "name": pack_name, "mods": []}
    hashes = {}
    for mod in mods:
        spec = {"id": mod["id"]}
        target = out/"mods"/mod["id"]
        if mod["runtime"]:
            shutil.copytree(mod["runtime"], target)
            spec["path"] = f"../../mods/{mod['id']}"
        for i, patch in enumerate(mod["patches"], start=1):
            prefix = f"{i:02d}-"
            name = Path("patches")/mod["id"]/(prefix + patch.name.removeprefix(prefix))
            (recipe/name).parent.mkdir(parents=True, exist_ok=True)
            shutil.copy2(patch, recipe/name)
            hashes[name.as_posix()] = hashlib.sha256(patch.read_bytes()).hexdigest()
            spec.setdefault("patches", []).append(name.as_posix())
        example = out/"nova/examples"/mod["id"]
        mirror_dlls = matches_example(target, example, mod["native"])
        for task in mod["native"]:
            host = "NovaCube" if task["side"] == "client" else "NovaServer"
            cmd = ["cl", "/nologo", "/LD", "/MD", "/O2", "/std:c++17", "/EHsc", "/DNOMINMAX",
                   "/DWIN32_LEAN_AND_MEAN", "/DNDEBUG", "/D_CRT_SECURE_NO_WARNINGS", "/DLUA_BUILD_AS_DLL"]
            if task["side"] == "server":
                cmd.append("/DCUBE_SERVER")
            with tempfile.TemporaryDirectory(prefix="nova-native-") as work:
                sources = [str(relative_file(target, p)) for p in native_sources(task)]
                subprocess.run([*cmd, "/I"+str(natives/"include"), "/I"+str(natives/"plasma/include"),
                                *sources, natives/"nova-lua.lib", natives/(host+".lib"), *task.get("libraries", []),
                                "/link", "/out:module.dll", "/export:luaopen_"+task["module"]], cwd=work, check=True)
                shutil.copy2(Path(work)/"module.dll", target/(task["module"]+".dll"))
                if mirror_dlls:
                    shutil.copy2(target/(task["module"]+".dll"), example/(task["module"]+".dll"))
            spec.setdefault("native", []).append(task)
        manifest["mods"].append(spec)
    if shaders:
        manifest["shaders"] = True
    (recipe/"pack.json").write_text(json.dumps(manifest, indent=2)+"\n", encoding="utf8")
    hashes.update({f"../../{name}": hashlib.sha256((out/name).read_bytes()).hexdigest()
                   for name in ["NovaCube.exe", "NovaServer.exe", "nova-lua.dll",
                                "nova/native/NovaCube.lib", "nova/native/NovaServer.lib"]})
    (recipe/"build-sha256.json").write_text(json.dumps(hashes, indent=2)+"\n", encoding="utf8")
