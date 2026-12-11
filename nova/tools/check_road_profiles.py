"""Measure the actual generated road and headroom across the starter Crown-road junction."""
import argparse
import csv
import json
from pathlib import Path

from stage_landmarks import survey


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("dist", type=Path)
    parser.add_argument("owned_game", type=Path)
    parser.add_argument("work", type=Path, help="New scratch directory for private survey installs")
    parser.add_argument("evidence", type=Path, help="New directory for per-column results")
    parser.add_argument("--seeds", type=int, nargs="+", default=[2015, 2017, 48136])
    args = parser.parse_args()
    work, evidence = args.work.resolve(), args.evidence.resolve()
    work.mkdir(parents=True, exist_ok=False)
    evidence.mkdir(parents=True, exist_ok=False)
    summary = []
    x, junction = 8340608, 8389600
    for seed in args.seeds:
        request = work / f"road-{seed}.tsv"
        columns = [(x, y) for y in range(junction - 96, junction + 65)]
        for offset in (-3, -2, -1, 1, 2, 3):
            columns.extend((x + offset, y) for y in range(junction - 12, junction + 13))
        request.write_text(f"# Display seed {seed}, Crown-road junction, four air blocks above road\n" +
                           "".join(f"road-profile {cx//256} {cy//256} {cx} {cy} 0\n" for cx, cy in columns), encoding="ascii")
        host = work / f"host-{seed}"
        survey(args.dist.resolve(), args.owned_game.resolve(), request, host, seed, quiet=True)
        with (host / "survey-request.tsv.results.tsv").open(newline="") as handle:
            rows = list(csv.DictReader(handle, delimiter="\t"))
        if [(int(row["x"]), int(row["y"])) for row in rows] != columns or any(
                int(row["seed"]) != seed for row in rows):
            raise RuntimeError(f"Seed {seed} yielded an incomplete or mismatched profile")
        heights = [int(row["z"]) for row in rows]
        failures = []
        with (evidence / f"{seed}-columns.tsv").open("x", encoding="ascii", newline="") as handle:
            out = csv.writer(handle, delimiter="\t", lineterminator="\n")
            out.writerow(("x", "y", "walkable_road_z", "crown_material", "field_top", "crown_travel_grade", "step"))
            for index, (row, height) in enumerate(zip(rows, heights)):
                same_lane = index > 0 and rows[index-1]["x"] == row["x"]
                step = height - heights[index-1] if same_lane and min(height, heights[index-1]) >= 0 else None
                if height < 0 or (step is not None and abs(step) > 1):
                    failures.append({"x": int(row["x"]), "y": int(row["y"]), "road_z": height, "step": step})
                out.writerow((row["x"], row["y"], height, row["target_x"], row["target_y"], row["target_z"], step))
        summary.append({"seed": seed, "pack": (host / "survey.plan").read_text(encoding="utf-8-sig").splitlines()[0],
                        "columns": len(rows), "checks": failures, "road_z_at_joint": heights[96]})
    (evidence / "summary.json").write_text(json.dumps(summary, indent=2) + "\n", encoding="utf-8")
    for row in summary:
        print(f"Seed {row['seed']}, {row['columns']} columns, {len(row['checks'])} obstructions or high steps")
    return int(any(row["checks"] for row in summary))


if __name__ == "__main__":
    raise SystemExit(main())
