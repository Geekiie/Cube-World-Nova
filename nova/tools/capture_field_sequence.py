"""Record a continuous sequence of unmodified game backbuffers from a live acceptance run."""
import argparse
import csv
from pathlib import Path
import re
import shutil
import subprocess
import time

from PIL import Image
from playtest_ui import Client


def record(folder, name, seconds, fps):
    if not re.fullmatch(r"[a-z0-9][a-z0-9_-]{0,31}", name):
        raise ValueError("Choose a short lowercase sequence name")
    target = folder / name
    target.mkdir(exist_ok=False)
    client = Client(folder / "ui.txt", 15)
    client.wait_screen("game")
    capture = folder / ("capture-" + name + ".bmp")
    rows = []
    start = time.monotonic()
    with (target / "frames.tsv").open("w", encoding="ascii", newline="") as log:
        writer = csv.DictWriter(log, fieldnames=("file", "tick_ms", "frame", "token"), delimiter="\t")
        writer.writeheader()
        while time.monotonic() - start < seconds:
            due = time.monotonic() + 1 / fps
            ack = client.command("shot", name)
            image_name = f"frame-{len(rows):04d}.png"
            with Image.open(capture) as shot:
                shot.convert("RGB").save(target / image_name, compress_level=1)
            row = dict(file=image_name, tick_ms=int(ack["tick_ms"]), frame=int(ack["frame"]), token=ack["token"])
            if rows and (row["token"] != rows[0]["token"] or row["frame"] <= rows[-1]["frame"]):
                raise RuntimeError("Native session or render sequence changed")
            rows.append(row)
            writer.writerow(row)
            log.flush()
            time.sleep(max(0, due - time.monotonic()))
    if len(rows) < 2:
        raise RuntimeError("Insufficient rendered frames")
    with (target / "timing.txt").open("w", encoding="ascii") as timing:
        for earlier, later in zip(rows, rows[1:]):
            timing.write(f"file '{earlier['file']}'\nduration {(later['tick_ms']-earlier['tick_ms'])/1000:.3f}\n")
        timing.write(f"file '{rows[-1]['file']}'\n")
    if shutil.which("ffmpeg"):
        subprocess.run(["ffmpeg", "-hide_banner", "-loglevel", "error", "-f", "concat", "-safe", "1",
                        "-i", "timing.txt", "-vf", "pad=ceil(iw/2)*2:ceil(ih/2)*2", "-fps_mode", "vfr",
                        "-c:v", "libx264", "-threads", "1", "-preset", "fast", "-crf", "18",
                        "-pix_fmt", "yuv420p", "-movflags", "+faststart", name+".mp4"], cwd=target, check=True)
    return target, len(rows), (rows[-1]["tick_ms"]-rows[0]["tick_ms"])/1000


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("folder", type=Path)
    parser.add_argument("name")
    parser.add_argument("--seconds", type=float, default=12)
    parser.add_argument("--fps", type=float, default=6)
    args = parser.parse_args()
    if not (0 < args.seconds <= 300 and 0 < args.fps <= 15):
        parser.error("Choose up to 300 seconds and 15 samples per second")
    print(*record(args.folder.resolve(), args.name, args.seconds, args.fps))
