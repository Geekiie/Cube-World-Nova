"""Time real player input over surveyed roads and compare the visited map to live shoreline/road voxels.

Run the client normally with NOVA_WALK_FIXTURE pointing to an empty result directory and
NOVA_PLAYTEST_INPUT pointing to its controls.txt. The fixture uses the same keys as a player.
Each seed gets separate baseline and living directories or files. Capture baseline instrumented
2.1.1 movement separately. A planned route has no measured time until a character walks it. Baseline
queues describe comparison waypoints. Only the post-walk foot samples establish whether a road existed.
"""
import argparse
import collections
import csv
import io
import json
import math
import os
from pathlib import Path
import sqlite3
import struct
import time
import zlib


SEEDS = (2015, 2017, 48136, 7349)


def rows(path):
    with path.open(encoding="utf-8", newline="") as source:
        yield from csv.DictReader(source, delimiter="\t")


def distance(a, b):
    return math.hypot(float(a["x"]) - float(b["x"]), float(a["y"]) - float(b["y"]))


class Stream:
    def __init__(self, path):
        self.file = path.open(encoding="utf-8")
        self.header = self.file.readline()
        self.last = None
        for row in csv.DictReader(self.file, delimiter="\t", fieldnames=self.header.strip().split("\t")):
            self.last = row

    def next(self):
        deadline = time.monotonic() + 12
        while time.monotonic() < deadline:
            offset = self.file.tell()
            line = self.file.readline()
            if line.endswith("\n"):
                row = next(csv.DictReader(io.StringIO(self.header + line), delimiter="\t"))
                if float(row["hp"]) <= 0:
                    raise RuntimeError("The walking character died")
                self.last = row
                return row
            self.file.seek(offset)
            time.sleep(.04)
        raise RuntimeError("The live player trace stopped")


def pulse(control, actions=(), duration=0):
    temporary = control.with_name(control.name + ".next")
    temporary.write_text(f"{time.time_ns()} {duration} 0 0 " + " ".join(actions), encoding="ascii")
    os.replace(temporary, control)


def calibrate(stream, control, key):
    first = stream.next()
    pulse(control, [key], 680)
    current = first
    while int(current["tick_ms"]) < int(first["tick_ms"]) + 1150:
        current = stream.next()
    dx, dy = float(current["x"]) - float(first["x"]), float(current["y"]) - float(first["y"])
    length = math.hypot(dx, dy)
    if length < .6:
        raise RuntimeError("Calibration could not move the player with " + key)
    return dx / length, dy / length


def archive(path, result):
    path.write_text(json.dumps(result, indent=2) + "\n", encoding="utf-8")


def walk(args):
    prefix = args.folder / f"{args.seed}-{args.layout}"
    route = [r for r in rows(Path(str(prefix) + "-queue.tsv")) if int(r["route"]) == args.lane]
    if args.returning:
        route.reverse()
    if not route:
        raise ValueError("The loaded town has no such road in its exported queue")
    stream = Stream(Path(str(prefix) + "-walk.tsv"))
    report = Path(str(prefix) + f"-lane{args.lane}-{'return' if args.returning else 'out'}.json")
    control = args.input or args.folder / "controls.txt"
    result = {"seed": args.seed, "layout": args.layout, "lane": args.lane, "complete": False,
              "endpoints": {k: route[0][k] for k in ("from_x", "from_y", "to_x", "to_y")}, "checkpoints": []}
    try:
        initial = stream.next()
        if distance(initial, route[0]) > 14:
            raise ValueError("The character must be at the selected route's departure point")
        forward = calibrate(stream, control, "forward")
        right = calibrate(stream, control, "right")
        if abs(forward[0]*right[0]+forward[1]*right[1]) > .6:
            raise RuntimeError("The two calibrated movement axes do not resolve ordinary movement")
        start = previous = stream.next()
        started = int(start["tick_ms"])
        travelled = road_samples = samples = 0
        for index, target in enumerate(route):
            best, progress = float("inf"), int(previous["tick_ms"])
            while True:
                now = stream.next()
                tick = int(now["tick_ms"])
                step = distance(previous, now)
                if step > 18 or tick - int(previous["tick_ms"]) > 3000:
                    raise RuntimeError("Player movement or streaming evidence was discontinuous")
                travelled += step
                samples += 1
                road_samples += int(now["feet"]) == 11
                previous = now
                dx, dy = float(target["x"]) - float(now["x"]), float(target["y"]) - float(now["y"])
                remaining = math.hypot(dx, dy)
                if remaining <= 2.1:
                    result["checkpoints"].append({"point": index, "section": target["section"], "tick_ms": tick,
                                                  "elapsed_s": (tick-started)/1000, "walked_blocks": round(travelled, 2),
                                                  "land": [int(now["land_x"]), int(now["land_y"])], "biome": int(now["biome"])})
                    break
                if remaining < best - .45:
                    best, progress = remaining, tick
                if tick-progress > 9000:
                    raise RuntimeError(f"Walk blocked at point {index} ({target['section']}) near {now['x']},{now['y']}")
                along, across = dx*forward[0]+dy*forward[1], dx*right[0]+dy*right[1]
                a = []
                if abs(along) > abs(across)*.42:
                    a.append("forward" if along > 0 else "back")
                if abs(across) > abs(along)*.42:
                    a.append("right" if across > 0 else "left")
                if tick-progress > 2400 and tick%1100 < 360:
                    a.append("jump")
                pulse(control, a, min(500, max(80, int(remaining*65))))
        result.update(complete=True, elapsed_s=(int(previous["tick_ms"])-started)/1000,
                      distance_blocks=round(travelled, 2), road_fraction=round(road_samples/max(1,samples),3))
    except Exception as exc:
        result["failure"] = str(exc)
        raise
    finally:
        pulse(control)
        stream.file.close()
        archive(report, result)
    return result


def read_tile(db, seed, zx, zy):
    geometry_seed = ((int(seed)*214013 + 2531011) >> 16) & 0x7fff
    for key in (f"novaSurvey2_{geometry_seed}_{zx}_{zy}", f"wollay1tile{zx}_{zy}", f"tile{zx}_{zy}"):
        item = db.execute("select value from blobs where key=?", (key,)).fetchone()
        if item:
            data = item[0]
            version, base, w, h, depth, n = struct.unpack_from("<6i", data)
            if version != 1 or w not in (32,64) or h != w or not 0 < depth < 1800 or n <= 0:
                raise ValueError("Unexpected saved map tile " + key)
            voxels = zlib.decompress(data[24:24+n])
            if len(voxels) != 3*w*h*depth:
                raise ValueError("Incomplete map tile " + key)
            return base, w, depth, voxels
    return None


def map_pixel(tile, x, y):
    base, w, depth, data = tile
    col = (x % 256)*w//256 + ((y % 256)*w//256)*w
    for z in reversed(range(depth)):
        at = 3*(col+z*w*w)
        rgb = tuple(data[at:at+3])
        if any(rgb):
            return (base+z)*8, rgb
    return None


def compare_map(args):
    prefix = args.folder / f"{args.seed}-{args.layout}"
    groups = collections.defaultdict(dict)
    for row in rows(Path(str(prefix) + "-verge.tsv")):
        x, y = int(row["x"]), int(row["y"])
        groups[x//4,y//4][x,y] = (int(row["type"]), int(row["z"]), tuple(int(row[c]) for c in ("r", "g", "b")))
    good, total, failures = collections.Counter(), collections.Counter(), []
    tiles, missing = {}, set()
    db = sqlite3.connect(args.map.resolve().as_uri()+"?mode=ro", uri=True)
    try:
        adjacent = set()
        def wet(values):
            return sum(t in (2,3) for t,z,rgb in values)>=13
        for (cx,cy), pixels in groups.items():
            if len(pixels)!=16:
                continue
            water = wet(pixels.values())
            if any(len(groups.get(q,{}))==16 and wet(groups[q].values())!=water
                   for q in ((cx+1,cy),(cx-1,cy),(cx,cy+1),(cx,cy-1))):
                adjacent.add((cx,cy))
            kind = "water" if water else "road" if sum(t==11 for t,z,rgb in pixels.values())>=13 else None
            if not kind:
                continue
            x,y=cx*4,cy*4
            key=x//256,y//256
            if key not in tiles:
                tiles[key] = read_tile(db,args.seed,*key)
            tile=tiles[key]
            total[kind]+=1
            if not tile:
                missing.add(key)
                continue
            pixel=map_pixel(tile,x,y)
            source=[(z,rgb) for t,z,rgb in pixels.values() if (t in (2,3) if water else t==11)]
            expected=sum(z for z,rgb in source)/len(source)
            expected_color=(61,125,189) if water else tuple(sum(rgb[k] for z,rgb in source)//len(source) for k in range(3))
            adequate_size=tile[1]==64 if args.layout=="living" else True
            if pixel and adequate_size and abs(pixel[0]-expected)<=4 and max(abs(a-b) for a,b in zip(pixel[1],expected_color))<=9:
                good[kind]+=1
            elif len(failures)<20:
                failures.append({"x":x,"y":y,"surface":kind,"actual_z":expected,"expected_rgb":expected_color,"map":pixel})
        return {"seed":args.seed,"cells":dict(total),"matching":dict(good),"shoreline_cells":len(adjacent),
                "missing_visited_tiles":sorted(missing),
                "complete":bool(adjacent and total["water"] and total["road"] and good==total), "mismatches":failures}
    finally:
        db.close()


if __name__ == "__main__":
    cli=argparse.ArgumentParser(description=__doc__)
    cli.add_argument("operation",choices=("walk","map","matrix"))
    cli.add_argument("--folder",type=Path,required=True)
    cli.add_argument("--seed",type=int,default=SEEDS[0])
    cli.add_argument("--layout",choices=("baseline","living"),default="living")
    cli.add_argument("--lane",type=int,default=0)
    cli.add_argument("--returning",action="store_true")
    cli.add_argument("--input",type=Path)
    cli.add_argument("--map",type=Path)
    a=cli.parse_args()
    if a.operation=="walk":
        print(json.dumps(walk(a),indent=2))
    elif a.operation=="map":
        if a.map is None:cli.error("map requires --map with the live map database path")
        result=compare_map(a)
        print(json.dumps(result,indent=2))
    else:
        for seed in SEEDS:
            for layout in ("baseline","living"):
                for lane in (0,1):
                    path=a.folder/f"{seed}-{layout}-lane{lane}-out.json"
                    value=json.loads(path.read_text(encoding="utf-8")) if path.is_file() else {}
                    print(seed,layout,lane,value.get("elapsed_s") if value.get("complete") else value.get("failure","pending"),sep="\t")
