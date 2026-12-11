"""Census the four settlement classes in a fresh host and compare a returning world's market records."""
import argparse
import csv
import json
import math
from pathlib import Path
import random

from stage_landmarks import sha256, survey


SIZES = {
    180: ("hamlet", 118, 129, 3, 5),
    300: ("trading-village", 141, 155, 4, 7),
    400: ("fortified-town", 164, 188, 6, 9),
    704: ("city", 257, 292, 10, 14),
}


def rows(path):
    with path.open(encoding="utf-8", newline="") as f:
        return list(csv.DictReader(f, delimiter="\t"))


def table(work, name):
    return work / ("survey-request.tsv." + name + ".tsv")


def seats(markets):
    return {(int(r["x"]), int(r["y"])) for r in markets if r["radius"] == "704"}


def require(condition, message):
    if not condition:
        raise ValueError(message)


def compare_return(original, returned):
    known = {"seed","territories","region_x","region_y","slot_x","slot_y","x","y","radius","record_seed"}
    require(original and returned and known <= original[0].keys() <= returned[0].keys(), "Incomplete market record table")
    fields = sorted(original[0])
    require([[row[k] for k in fields] for row in original] == [[row[k] for k in fields] for row in returned],
            "Returning world market records changed from its captured reference")
    require(all(r["territories"] in ("0","1","2") and r["radius"] != "300" for r in returned),
            "Returning earlier world received new geography")


def verify_samples(samples):
    observed = set()
    for r in samples:
        radius = int(r["radius"])
        label, lo, hi, shallow, deep = SIZES[radius]
        require(radius not in observed, f"Duplicate sample for {radius}")
        observed.add(radius)
        require(r["settlement_class"] == label and lo <= int(r["extent"]) <= hi, f"Wrong {label} footprint: {r}")
        require(shallow <= int(r["depth"]) <= deep and len(r["floor_biomes"]) == int(r["depth"]), f"Wrong {label} depth: {r}")
        require(int(r["residents"]) > 0 and int(r["guild"]) > 0, f"Unoccupied {label}")
        freight = tuple(int(r[k]) for k in ("freight_factors","freight_carriers","wholesale_materials","carrier_stops"))
        if radius == 300:
            require(freight[0:2] == (1,1) and freight[2] in (28,29,30) and freight[3] == 20,
                    f"Unstaffed yard, unexpected inventory or incomplete freight route: {freight}")
        else:
            require(freight == (0,0,0,0), f"Extraneous freight station on {label}: {freight}")
    require(observed == set(SIZES), f"Incomplete classes: {observed}")


def run(args):
    seed = args.seed
    dist, game, regions, work = (p.resolve() for p in (args.dist, args.game, args.regions, args.work))
    work.mkdir(parents=True, exist_ok=False)
    fresh, census = work/"fresh", work/"census"
    survey(dist, game, regions, fresh, seed, quiet=True)
    markets = rows(table(fresh, "markets"))
    require(markets and all(r["territories"] == "3" for r in markets), "Fresh host did not use market version 3")
    cities = seats(markets)
    require(len(cities) >= 2, "Choose enough map windows to measure more than one city")
    closest = min(math.dist(a,b) for a in cities for b in cities if a != b)
    require(closest >= math.sqrt(2)*2048-.01, "Regional seats too close")
    plan = work/"census.tsv"
    rng = random.Random(19000 + seed)
    with plan.open("w", encoding="ascii") as f:
        print(f"# Display seed {seed}, one generated settlement per class.", file=f)
        for radius in SIZES:
            pool = sorted((int(r["x"]),int(r["y"])) for r in markets if int(r["radius"]) == radius)
            require(pool, f"Survey included no radius {radius} settlement")
            x,y = rng.choice(pool)
            print("town-census", x//256, y//256, x, y, 0, file=f)
    survey(dist, game, plan, census, seed, quiet=True, source_world=fresh/"Save"/f"world_server_{seed}.db")
    samples = rows(table(census,"towns"))
    verify_samples(samples)
    result = dict(seed=seed, server_sha256=sha256(dist/"NovaServer.exe"), minimum_city_distance=closest,
                  market_counts={label:sum(int(r["radius"]) == n for r in markets) for n,(label,*_) in SIZES.items()},
                  samples=samples)
    if args.existing:
        old = work/"return"
        original_hash = sha256(args.existing)
        survey(dist, game, regions, old, seed, quiet=True, source_world=args.existing.resolve())
        original = rows(args.reference)
        returned = rows(table(old, "markets"))
        compare_return(original,returned)
        require(original_hash == sha256(args.existing), "Source world changed during inspection")
        if returned[0]["territories"] == "2":
            require(seats(returned) == cities, "Historic regional seats moved in the fresh geography")
        result.update(returned_rows=len(returned), returned_version=int(returned[0]["territories"]), source_sha256=original_hash)
    (work/"report.json").write_text(json.dumps(result, indent=2) + "\n", encoding="utf-8")
    print(json.dumps(result, indent=2))


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    for arg in ("dist","game","regions","work"):
        parser.add_argument("--"+arg, type=Path, required=True)
    parser.add_argument("--seed", type=int, default=2015)
    parser.add_argument("--existing", type=Path, help="Earlier dedicated-world database to reopen in an isolated host")
    parser.add_argument("--reference", type=Path, help="Earlier native markets.tsv for the same database and windows")
    args = parser.parse_args()
    if bool(args.existing) != bool(args.reference):
        parser.error("--existing and --reference must be supplied together")
    run(args)
