"""Read a traveler's discovered 32-block cells from a copied personal map database."""
import argparse
import json
import math
from pathlib import Path
import sqlite3
import struct


def read_chart(path, scope, eye, locations):
    uri = path.resolve().as_uri() + "?mode=ro"
    totals = {"inked_cells": 0, "sampled_cells": 0, "seen_outside_standing_zone": 0}
    farthest = 0.0
    answers = {f"{x},{y}": {"discovered": False} for x, y in locations}
    requested = {}
    for x, y in locations:
        requested.setdefault((x // 256, y // 256), []).append((x, y))
    with sqlite3.connect(uri, uri=True) as db:
        db.execute("PRAGMA query_only=ON")
        for key, raw in db.execute("SELECT key,value FROM blobs WHERE key GLOB ?", (scope + "/footsteps/*",)):
            zx, zy = map(int, key.rsplit("/", 1)[1].split("_"))
            if len(raw) not in (8, 400):
                raise ValueError(f"Unknown chart encoding in {key} ({len(raw)} bytes)")
            ink = struct.unpack_from("<Q", raw)[0]
            measured = struct.unpack_from("<Q", raw, 8)[0] if len(raw) == 400 else 0
            if measured & ~ink:
                raise ValueError(f"A sampled cell is missing its discovery bit in {key}")
            totals["inked_cells"] += ink.bit_count()
            totals["sampled_cells"] += measured.bit_count()
            if eye and (zx, zy) != (eye[0] // 256, eye[1] // 256):
                totals["seen_outside_standing_zone"] += ink.bit_count()
            if eye:
                for cell in range(64):
                    if ink & (1 << cell):
                        dx = zx*256 + 32*(cell%8) + 16 - eye[0]
                        dy = zy*256 + 32*(cell//8) + 16 - eye[1]
                        farthest = max(farthest, math.hypot(dx, dy))
            for x, y in requested.get((zx, zy), []):
                cell = (y%256)//32*8 + (x%256)//32
                result = {"discovered": bool(ink & (1 << cell))}
                if measured & (1 << cell):
                    h, r, g, b = struct.unpack_from("<hBBBx", raw, 16+cell*6)
                    result.update(height=h, rgb=[r, g, b])
                answers[f"{x},{y}"] = result
    return {**totals, "farthest_ink_from_eye": round(farthest, 2) if eye else None,
            "requested_cells": answers}


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("database", type=Path)
    parser.add_argument("--scope", help="Full personal chart prefix, omitting the closing slash")
    parser.add_argument("--eye", type=int, nargs=2, metavar=("X", "Y"))
    parser.add_argument("--cell", type=int, nargs=2, action="append", default=[], metavar=("X", "Y"))
    args = parser.parse_args()
    if not args.database.is_file():
        parser.error("Supply the captured map database")
    if not args.scope:
        with sqlite3.connect(args.database.resolve().as_uri()+"?mode=ro", uri=True) as db:
            print(json.dumps([r[0] for r in db.execute(
                "SELECT DISTINCT substr(key,1,instr(key,'/footsteps/')-1) FROM blobs "
                "WHERE key GLOB 'nova/charts/v1/*/footsteps/*' ORDER BY 1")], indent=2))
        return
    print(json.dumps(read_chart(args.database, args.scope.rstrip("/"), args.eye, args.cell), indent=2))


if __name__ == "__main__":
    main()
