"""Rebuild the Nova models that are based on Cube World Alpha's own models, from your own copy of the game.

Some Nova models are recolours or edits of models that ship with Cube World Alpha. Those shapes belong to the
game, so this repository does not contain them. It holds only Nova's changes (nova/vanilla-models): for each
such model, the name of the game model it starts from and what Nova did to it. This tool reads the game models
from your own data1.db, applies the changes and writes the finished models into nova/mods, where the build
expects them. Every result is checked against a recorded SHA-256.

    python nova/tools/restore_vanilla_models.py --game "C:\\Games\\Cube World Alpha"

--check verifies that every model can be rebuilt and matches, without writing anything. A build from the source
(nova/Build-From-Source.cmd) runs this for you. The player's installer (Install Nova.cmd) does the same work
itself, in nova/setup/Install-Nova.ps1, so players need no Python.
"""
import argparse
import hashlib
import json
import sqlite3
import struct
import sys
import zlib
from pathlib import Path

KEEP, REMOVE, RECOLOUR = 0, 1, 2


def unscramble(data, offsets):
    value = bytearray(data)
    size = len(value)
    count = len(offsets)
    for i in range(size - 1, -1, -1):
        j = (i + offsets[i % count]) % size
        value[i], value[j] = value[j], value[i]
    return bytes(value).translate(bytes(255 - i for i in range(256)))


def flipped(grid, dims, flip):
    """Mirror a model's voxels along the axes named in flip (bit 0 x, bit 1 y, bit 2 z)."""
    if not flip:
        return grid
    x_size, y_size, z_size = dims
    out = bytearray(len(grid))
    for z in range(z_size):
        sz = z_size - 1 - z if flip & 4 else z
        for y in range(y_size):
            sy = y_size - 1 - y if flip & 2 else y
            for x in range(x_size):
                sx = x_size - 1 - x if flip & 1 else x
                a = 3 * ((z * y_size + y) * x_size + x)
                b = 3 * ((sz * y_size + sy) * x_size + sx)
                out[a:a + 3] = grid[b:b + 3]
    return bytes(out)


def apply(base, delta):
    """base: a game model file. delta: Nova's changes. Returns the finished Nova model file."""
    bx, by, bz = struct.unpack_from("<3I", base)
    if len(base) != 12 + 3 * bx * by * bz:
        raise ValueError("unexpected game model size")
    nx, ny, nz, dx, dy, dz, flip, filled = struct.unpack_from("<3I3iII", delta)
    at = struct.calcsize("<3I3iII")
    grid = flipped(base[12:], (bx, by, bz), flip)
    out = bytearray(3 * nx * ny * nz)
    seen = 0
    for z in range(bz):
        for y in range(by):
            row = 3 * (z * by + y) * bx
            for x in range(bx):
                colour = grid[row + 3 * x:row + 3 * x + 3]
                if colour == b"\0\0\0":
                    continue
                seen += 1
                op = delta[at]
                at += 1
                if op == REMOVE:
                    continue
                if op == RECOLOUR:
                    colour = delta[at:at + 3]
                    at += 3
                elif op != KEEP:
                    raise ValueError("unknown change")
                tx, ty, tz = x + dx, y + dy, z + dz
                if not (0 <= tx < nx and 0 <= ty < ny and 0 <= tz < nz):
                    raise ValueError("change outside the model")
                target = 3 * ((tz * ny + ty) * nx + tx)
                out[target:target + 3] = colour
    if seen != filled:
        raise ValueError("the game model has a different shape than expected")
    (added,) = struct.unpack_from("<I", delta, at)
    at += 4
    for _ in range(added):
        (index,) = struct.unpack_from("<I", delta, at)
        out[3 * index:3 * index + 3] = delta[at + 4:at + 7]
        at += 7
    if at != len(delta):
        raise ValueError("trailing change data")
    return struct.pack("<3I", nx, ny, nz) + bytes(out)


def restore(game, nova, check=False):
    """Rebuild every listed model under `nova` from the data1.db in `game`. Returns (total, written, same)."""
    store = nova / "vanilla-models"
    index = json.loads((store / "index.json").read_text(encoding="utf-8"))
    if index.get("format") != 2:
        raise SystemExit("Unknown vanilla-models format.")
    database = game / "data1.db"
    if not database.is_file():
        raise SystemExit(f"data1.db was not found in {game}. Point --game at your Cube World Alpha folder.")
    offsets = index["scramble"]
    deltas = zlib.decompress((store / "deltas.bin").read_bytes())
    source = sqlite3.connect(f"file:{database.as_posix()}?mode=ro", uri=True)
    bases = {}
    written = same = 0
    for entry in index["models"]:
        name = entry["base"]
        if name not in bases:
            row = source.execute("select value from blobs where key=?", (name,)).fetchone()
            if row is None:
                raise SystemExit(f"Your game data has no model named {name}. Nova needs the 2013 Alpha's data1.db.")
            bases[name] = unscramble(row[0], offsets)
        try:
            model = apply(bases[name], deltas[entry["offset"]:entry["offset"] + entry["length"]])
        except ValueError as problem:
            raise SystemExit(f"{entry['path']}: {problem} (game model {name}). "
                             "Your copy of the game may be a different version than the one Nova is built for.")
        if hashlib.sha256(model).hexdigest() != entry["sha256"]:
            raise SystemExit(f"{entry['path']}: the rebuilt model differs from the recorded one (game model {name}). "
                             "Your copy of the game may be a different version than the one Nova is built for.")
        target = nova / entry["path"]
        if target.is_file() and target.read_bytes() == model:
            same += 1
            continue
        if not check:
            target.parent.mkdir(parents=True, exist_ok=True)
            target.write_bytes(model)
        written += 1
    source.close()
    return len(index["models"]), written, same


def main():
    here = Path(__file__).resolve().parent
    parser = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    parser.add_argument("--game", type=Path, required=True, help="Your Cube World Alpha folder (it holds data1.db)")
    parser.add_argument("--nova", type=Path, default=here.parent, help="This repository's nova folder")
    parser.add_argument("--check", action="store_true", help="Verify only; write nothing")
    args = parser.parse_args()
    total, written, same = restore(args.game, args.nova, args.check)
    if args.check:
        print(f"{total} models can be rebuilt from this game and match; {same} are already in place.")
    else:
        print(f"{total} models rebuilt from your game: {written} written, {same} already in place.")


if __name__ == "__main__":
    sys.exit(main())
