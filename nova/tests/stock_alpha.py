"""Check the installer against a 2013 Alpha folder, without starting the game.

    python -B nova/tests/stock_alpha.py "C:\\Games\\Cube World Alpha"

Only copies the expected game resources into a temporary folder. No live saves,
installation scripts in the original game, or user-specific script data are used.
"""
from pathlib import Path
import hashlib
import json
import os
import runpy
import shutil
import subprocess
import sys
import tempfile

NOVA = Path(__file__).resolve().parents[1]
RESOURCES = ("data1.db", "data2.db", "data3.db", "data4.db", "gui.plx", "cursor.plx", "start.plx",
             "help.plx", "quest-tag.plx", "logo.bmp", "resource1.dat", "resource2.dat", "FreeImage.dll")


def digest(path):
    return hashlib.sha256(path.read_bytes()).hexdigest()


def install(game, expected):
    result = subprocess.run(
        ["powershell.exe", "-NoProfile", "-NonInteractive", "-ExecutionPolicy", "Bypass", "-File",
         str(NOVA / "setup/Install-Nova.ps1"), "-Game", str(game)],
        capture_output=True, text=True, errors="replace", stdin=subprocess.DEVNULL,
        env=dict(os.environ, NOVA_NO_OPEN="1"),
        creationflags=subprocess.CREATE_NO_WINDOW | subprocess.BELOW_NORMAL_PRIORITY_CLASS,
        timeout=1800,
    )
    if (result.returncode == 0) != expected:
        raise AssertionError(result.stdout + result.stderr)
    return result.stdout


def verify(source, game):
    tool = runpy.run_path(str(NOVA / "tools/build_nova.py"))
    assert set(tool["OWNED"]) == set(RESOURCES)
    for name in RESOURCES:
        if name != "data4.db":
            shutil.copyfile(source / name, game / name)
    assert "Missing: data4.db" in install(game, False)
    assert not (game / "Play Nova").exists()
    print("Missing data4.db still prevents an incomplete install.")
    shutil.copyfile(source / "data4.db", game / "data4.db")
    assert tool["find_game"](game / "download") == game
    original = {n: digest(game / n) for n in RESOURCES}
    play = game / "Play Nova"
    manifest = json.loads((NOVA / "prebuilt/manifest.json").read_bytes())
    fp = manifest["fingerprint"]
    assert "db.dat" not in manifest["files"]
    print("Installing from the thirteen stock resources with no db.dat ...")
    install(game, True)
    assert not (play / "db.dat").exists() and not (game / "db.dat").exists()
    assert fp in (play / "NOVA-VERSION.txt").read_text()
    assert not any(line.startswith("db.dat\t") for line in (play / "nova/state/pack-hashes.tsv").read_text().splitlines())
    for name, (_, expected) in manifest["files"].items():
        assert digest(play / name) == expected, name
    models = json.loads((NOVA / "vanilla-models/index.json").read_bytes())["models"]
    for entry in models:
        assert digest(play / "nova/content" / entry["path"].removeprefix("mods/")) == entry["sha256"]
    print("Matched", len(manifest["files"]) + len(models), "files and the published multiplayer fingerprint.")
    saved = ["Save/characters.db", "Save/worlds.db", "Save/world_example.db", "Save/map_example.db",
             "server.cfg", "options.cfg", "nova/controls.cfg", "nova/state/server/test.txt"]
    for name in saved:
        path = play / name
        path.parent.mkdir(exist_ok=True, parents=True)
        path.write_bytes(name.encode())
    (game / "db.dat").write_bytes(b"old source fixture")
    (play / "db.dat").write_bytes(b"unrelated existing fixture")
    print("Reinstalling with different legacy files and saved worlds ...")
    install(game, True)
    assert (game / "db.dat").read_bytes() == b"old source fixture"
    assert (play / "db.dat").read_bytes() == b"unrelated existing fixture"
    assert fp in (play / "NOVA-VERSION.txt").read_text()
    for name in saved:
        assert (play / name).read_bytes() == name.encode(), name
    assert all(digest(game / n) == original[n] for n in RESOURCES)
    print("Existing data, settings and fingerprints remained unchanged.")


if __name__ == "__main__":
    with tempfile.TemporaryDirectory(prefix="stock-alpha-") as temp:
        verify(Path(sys.argv[1]).resolve(), Path(temp))
