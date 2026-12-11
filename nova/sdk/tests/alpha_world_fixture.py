"""Regenerate the unmodified Alpha server world used by the Lantern Vale compatibility check."""
import argparse
import hashlib
import shutil
import sqlite3
import subprocess
import time
from pathlib import Path

from server_workspace import server_workspace

SEED = 341127
FIXTURES = Path(__file__).resolve().parent / "fixtures"
WORLD = f"world_server_{SEED}.db"


def stage_assets(game, root):
    for source in game.iterdir():
        if source.is_file() and source.suffix.lower() in {".dll", ".db", ".dat", ".plx", ".bmp"}:
            shutil.copy2(source, root / source.name)


def generate(game, destination):
    with server_workspace() as root:
        stage_assets(game, root)
        exe = root / "NovaServer.exe"
        shutil.copy2(game / "Server.exe", exe)
        (root / "Save").mkdir()
        (root / "server.cfg").write_text(str(SEED))
        world = root / "Save" / WORLD
        with (root / "vanilla.log").open("wb") as output:
            proc = subprocess.Popen([exe], cwd=root, stdin=subprocess.PIPE, stdout=output, stderr=output,
                                    creationflags=subprocess.CREATE_NO_WINDOW)
            try:
                deadline = time.monotonic() + 60
                while time.monotonic() < deadline and proc.poll() is None:
                    if world.is_file() and b"Server started" in (root / "vanilla.log").read_bytes():
                        # Stock Alpha holds SQLite's exclusive lock until exit.
                        # Its world clock is checkpointed once per ten seconds.
                        time.sleep(15)
                        break
                    time.sleep(.25)
                else:
                    raise RuntimeError(f"Alpha clock missing; files={list((root/'Save').iterdir())}; " +
                                       (root / "vanilla.log").read_text(errors="replace"))
            finally:
                if proc.poll() is None:
                    try:
                        proc.communicate(b"q\n", timeout=30)
                    except subprocess.TimeoutExpired:
                        proc.kill()
                        proc.wait()
        with sqlite3.connect(world) as db:
            assert db.execute("SELECT length(value) FROM blobs WHERE key='time'").fetchone() == (8,)
        db.close()
        destination.parent.mkdir(parents=True, exist_ok=True)
        shutil.copy2(world, destination)
        print("Original Alpha server SHA-256", hashlib.sha256(exe.read_bytes()).hexdigest())
        print("Alpha world SHA-256", hashlib.sha256(destination.read_bytes()).hexdigest(), destination)


if __name__ == "__main__":
    p = argparse.ArgumentParser(description=__doc__)
    p.add_argument("game", type=Path)
    p.add_argument("destination", type=Path, default=FIXTURES / WORLD, nargs="?")
    args = p.parse_args()
    generate(args.game.resolve(), args.destination.resolve())
