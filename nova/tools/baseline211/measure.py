"""Summarize a bounded, actually observed baseline walk or quiet interval."""
import argparse
import csv
import json
import math
from pathlib import Path


def measure(path,start,end,label):
    with path.open(newline="",encoding="utf8") as file:
        rows=[r for r in csv.DictReader(file,delimiter="\t") if start<=int(r["tick_ms"])<=end and r.get("frame_ms")]
    if len(rows)<2:raise ValueError("Need two observed position samples inside the requested interval")
    def position(r):return tuple(float(r[k]) for k in ("x","y","z"))
    a,b=rows[0],rows[-1];at,bt=int(a["tick_ms"]),int(b["tick_ms"])
    step=sum(math.dist(position(x)[:2],position(y)[:2]) for x,y in zip(rows,rows[1:]))
    frames=sorted(int(n) for row in rows[1:] for n in row["frame_ms"].split(","))
    on_road=sum(int(r["feet_type"])==11 for r in rows)
    elapsed=(bt-at)/1000
    return dict(label=label,seed=int(a["seed"]),world=a["world"],tick_min=at,tick_max=bt,elapsed_s=round(elapsed,3),
                beginning=position(a),ending=position(b),displacement_xy=round(math.dist(position(a)[:2],position(b)[:2]),3),
                path_length_xy=round(step,3),blocks_per_second=round(step/elapsed,3),observations=len(rows),
                max_observation_gap_ms=max(int(y["tick_ms"])-int(x["tick_ms"]) for x,y in zip(rows,rows[1:])),
                road_fraction=round(on_road/len(rows),4),minimum_mesh_radius=min(float(r["mesh_radius"]) for r in rows),
                total_frames=len(frames),sample_fps=round(1000*len(frames)/sum(frames),2),median_frame_ms=frames[len(frames)//2],
                p95_frame_ms=frames[math.ceil(len(frames)*.95)-1],p99_frame_ms=frames[math.ceil(len(frames)*.99)-1],
                maximum_frame_ms=max(frames))


if __name__=="__main__":
    cli=argparse.ArgumentParser(description=__doc__)
    cli.add_argument("trace",type=Path);cli.add_argument("start",type=int);cli.add_argument("end",type=int)
    cli.add_argument("label");cli.add_argument("--output",type=Path)
    args=cli.parse_args();result=json.dumps(measure(args.trace,args.start,args.end,args.label),indent=2)
    if args.output:args.output.write_text(result+"\n",encoding="utf8")
    print(result)
