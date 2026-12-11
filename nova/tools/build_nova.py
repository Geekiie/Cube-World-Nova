"""Build Cube World Nova from this repository and your own Cube World Alpha, into a folder you can play from.

    nova\\Build-From-Source.cmd                      (this repository sits in or inside your Cube World Alpha folder)
    nova\\Build-From-Source.cmd --game "C:\\Games\\Cube World Alpha" --output "D:\\Games\\Play Nova"

Steps: rebuild the models that start from the game's own (restore_vanilla_models.py), compile the two programs
from alpha/ with the SDK (nova/sdk/build.py, one compiler job at below-normal priority), then lay the result
out as a play folder and copy your own game files beside it. Your original game folder is only read.
"""
import argparse
import runpy
import shutil
import sys
from pathlib import Path

HERE = Path(__file__).resolve().parent
NOVA = HERE.parent
REPO = NOVA.parent
OWNED = ("data1.db", "data2.db", "data3.db", "data4.db", "db.dat", "gui.plx", "cursor.plx", "start.plx",
         "help.plx", "quest-tag.plx", "logo.bmp", "resource1.dat", "resource2.dat", "FreeImage.dll")


def find_game(start):
    for folder in [start, *start.parents][:4]:
        if all((folder / name).is_file() for name in OWNED):
            return folder
    return None


def play_name(rel):
    """Where a built file sits in the play folder ('' = left out): two programs on top, the rest under nova."""
    if "/" not in rel and rel.endswith(".cmd"):
        return ""
    if rel == "Cube World Mod Launcher.exe":
        return "nova/bin/NovaPlan.exe"
    if rel == "Cube World Mod Launcher.exe.config":
        return "nova/bin/NovaPlan.exe.config"
    if rel.startswith("mods/"):
        return "nova/content/" + rel[5:]
    if "/" not in rel and rel.endswith(".md"):
        return "nova/docs/" + rel
    return rel


def ready_source(alpha, src, mods):
    # alpha/ in this repository already is Nova's source: there is nothing to patch.
    shutil.copytree(alpha, src, dirs_exist_ok=True,
                    ignore=shutil.ignore_patterns(".git", "build", "build-*", "__pycache__"))


def main():
    parser = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    parser.add_argument("--game", type=Path, help="Your Cube World Alpha folder. Default: the folder this repository sits in")
    parser.add_argument("--output", type=Path, help='The play folder to make or update. Default: "Play Nova" in the game folder')
    parser.add_argument("--work", type=Path, default=REPO / "build-nova", help="Scratch folder for the build")
    args = parser.parse_args()
    game = args.game.resolve() if args.game else find_game(REPO)
    if game is None:
        raise SystemExit("Put these files in or inside your Cube World Alpha folder, or pass --game with that folder.")
    missing = [name for name in OWNED if not (game / name).is_file()]
    if missing:
        raise SystemExit(f"{game} is not a complete Cube World Alpha folder. Missing: {', '.join(missing)}")
    play = (args.output or game / "Play Nova").resolve()
    if play == game:
        raise SystemExit("Choose a play folder other than the game folder itself, so the original stays untouched.")
    work = args.work.resolve()
    dist = work / "dist"

    sys.path.insert(0, str(HERE))
    from restore_vanilla_models import restore
    total, written, same = restore(game, NOVA)
    print(f"{total} models rebuilt from your game: {written} written, {same} already in place.", flush=True)

    if dist.exists():
        shutil.rmtree(dist)
    sys.path.insert(0, str(NOVA / "sdk"))
    import engine_pack
    engine_pack.prepare = ready_source
    sys.argv = [str(NOVA / "sdk/build.py"), "--alpha", str(REPO / "alpha"), "--pack", str(NOVA / "pack.json"),
                "--work", str(work / "obj"), "--output", str(dist)]
    runpy.run_path(sys.argv[0], run_name="__main__")

    copied = 0
    for path in sorted(dist.rglob("*")):
        rel = play_name(path.relative_to(dist).as_posix()) if path.is_file() else ""
        if rel:
            target = play / rel
            target.parent.mkdir(parents=True, exist_ok=True)
            shutil.copyfile(path, target)
            copied += 1
    for name in OWNED:
        if not (play / name).is_file() or (play / name).stat().st_size != (game / name).stat().st_size:
            shutil.copyfile(game / name, play / name)
    print(f"Cube World Nova is ready in {play} ({copied} files). Start NovaCube.exe there to play.")


if __name__ == "__main__":
    main()
