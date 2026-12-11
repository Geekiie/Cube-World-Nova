"""Ship a matched distribution and a standalone SDK (bring the Alpha source and owned assets)."""
import argparse
import os
from pathlib import Path
import tempfile
from zipfile import ZipFile, ZIP_DEFLATED

sdk = Path(__file__).resolve().parent
root = sdk.parent
parser = argparse.ArgumentParser()
parser.add_argument("--distribution", type=Path, default=root/"package")
parser.add_argument("--output", type=Path, default=root, help="Directory for the deliverable ZIP(s)")
mode = parser.add_mutually_exclusive_group()
mode.add_argument("--kit-only", action="store_true")
mode.add_argument("--player-only", action="store_true")
args = parser.parse_args()
dist = args.distribution.resolve()
output = args.output.resolve()
if output.is_relative_to(dist) or output.is_relative_to(sdk):
    parser.error("Place ZIPs outside the input package and SDK")
required = ["Cube World Mod Launcher.exe", "NovaCube.exe", "NovaServer.exe", "nova-lua.dll",
            "nova/native/NovaCube.lib", "nova/native/NovaServer.lib", "nova/ids.lua", "nova/api.lua"]
for name in required:
    if not (dist/name).is_file():
        parser.error(f"Missing distribution input: {dist/name}")
for vanilla in ("Cube.exe", "data1.db", "Server.exe", "Save"):
    if (dist/vanilla).exists():
        parser.error("Use the distribution directory, not a game installation containing assets or saves.")
output.mkdir(parents=True, exist_ok=True)


def add_distribution(archive, prefix):
    for file in sorted(dist.rglob("*")):
        rel = file.relative_to(dist).as_posix()
        if file.is_file() and not rel.startswith(("nova/state/", "nova/logs/")):
            archive.write(file, prefix+rel)
    if not (dist/"mods").is_dir() or not any((dist/"mods").iterdir()):
        archive.writestr(prefix+"mods/", b"")


def make_zip(name, author):
    with tempfile.TemporaryDirectory(dir=output) as staging:
        draft = Path(staging)/name
        with ZipFile(draft, "w", compression=ZIP_DEFLATED, compresslevel=6) as archive:
            add_distribution(archive, "package/" if author else "")
            if author:
                archive.write(root/"README.md", "README.md")
                for path in sorted(sdk.rglob("*")):
                    rel = path.relative_to(sdk)
                    if path.is_file() and "__pycache__" not in rel.parts and path.suffix not in {".pyc", ".lib"}:
                        archive.write(path, "sdk/"+rel.as_posix())
        with ZipFile(draft) as archive:
            corrupt = archive.testzip()
            if corrupt:
                raise ValueError(f"ZIP integrity check failed for {corrupt}")
        os.replace(draft, output/name)
    print(output/name, (output/name).stat().st_size)


if not args.kit_only:
    make_zip("Cube-World-Nova.zip", False)
if not args.player_only:
    make_zip("Nova-AI-Kit.zip", True)
