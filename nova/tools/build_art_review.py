"""Publish a local thumbnail gallery and an independent full-resolution copy of each generated design."""
import argparse
import csv
import hashlib
import html
import json
import os
import re
import shutil
from datetime import datetime, timezone
from pathlib import Path
from urllib.parse import quote
from PIL import Image

KIT = Path(__file__).resolve().parents[1]
ROOT = KIT.parents[1]
LIB = KIT / "design-references/alpha-gameplay"
FAMILIES = {
    "biomes": "Biomes", "bosses": "Bosses", "combat": "Combat",
    "chronicle-camp-and-legacy": "Chronicle, camp and legacy", "field-guide": "Field guide",
    "scar-and-the-underways": "Scar and underways", "streets-and-civic-life": "Streets and civic life",
    "sky-and-country": "Sky and countryside"
}
REVISED = {"charged-sword-edge": "Earlier sword draft", "holy-hammer": "Earlier hammer draft",
           "thrown-spear": "Earlier spear draft", "01-the-fishing-bank": "Earlier fishing draft"}
def digest(path):
    with path.open("rb") as inp:
        return hashlib.file_digest(inp, "sha256").hexdigest()

def label(stem):
    return re.sub(r"^\d+-", "", stem).replace("-", " ").replace("_", " ").capitalize()

def panel_subjects():
    subjects = {}
    for name, position, note, revision in (
        ("matched-targets.tsv", "visible_position", "matched_visual_target", False),
        ("redraws-and-limits.tsv", "position", "what_needs_another_design", True),
    ):
        with (LIB / "field-guide" / name).open(encoding="utf-8-sig", newline="") as stream:
            for row in csv.DictReader(stream, delimiter="\t"):
                subject = dict(title=row["named_feature"], position=row[position], note=row[note], revision=revision)
                group = subjects.setdefault(row["sha256"], [])
                if subject not in group:
                    group.append(subject)
    return subjects

def files(options):
    for group in sorted(LIB.iterdir()):
        if group.is_dir():
            for src in sorted(group.rglob("*.png")):
                if any(folder.startswith("native-") or folder=="source-inputs" for folder in src.relative_to(group).parts[:-1]):
                    continue
                yield src, FAMILIES.get(group.name,label(group.name)), REVISED.get(src.stem,"Design")
    for src in sorted((ROOT/".nova-work/field-circuits/rejected-underways-iterations").glob("*.png")):
        yield src,"Scar and underways","Earlier draft"
    for family, folder in options:
        for src in sorted(folder.glob("*.png")):
            yield src, family, "Original draft"

def publish(out, inputs):
    out.mkdir(parents=True,exist_ok=True)
    thumbnails=out/"Thumbnails"
    thumbnails.mkdir(exist_ok=True)
    manifest=out/"gallery.json"
    previous=json.loads(manifest.read_bytes()) if manifest.exists() else []
    entries={a["sha256"]:a for a in previous}
    by_panel=panel_subjects()
    original_times={}
    authored_times={}
    current=set()
    for src,group,status in files(inputs):
        h=digest(src)
        if status=="Original draft":
            stamp=src.stat()
            generated=getattr(stamp,"st_birthtime_ns",stamp.st_mtime_ns)//1_000_000
            original_times[h]=min(generated,original_times.get(h,generated))
        elif "production" in src.parts:
            authored_times[h]=src.stat().st_mtime_ns//1_000_000
        if h in current:
            continue
        current.add(h)
        old=entries.get(h)
        uid="ART-"+h[:10].upper()
        title=label(src.stem) if not src.stem.startswith("exec-") else group+" draft "+uid[4:]
        default=Path(group)/(title+" - "+uid+".png")
        rel=Path(old["file"]) if old else default
        target=out/rel
        target.parent.mkdir(parents=True,exist_ok=True)
        if not target.exists():
            shutil.copyfile(src,target)
            if digest(target)!=h:
                raise RuntimeError(f"Copy verification failed for {target}")
        thumb_name=uid+".jpg"
        thumb=thumbnails/thumb_name
        if not thumb.exists():
            with Image.open(src) as frame:
                frame.thumbnail((544,332),Image.Resampling.LANCZOS)
                frame.convert("RGB").save(thumb,quality=83,optimize=True)
        entries[h]=dict(id=uid,title=title,group=group,status=status,file=rel.as_posix(),
                        thumb="Thumbnails/"+thumb_name,sha256=h,subjects=by_panel.get(h,[]),
                        generated_ms=(old or {}).get("generated_ms"),
                        date_origin=(old or {}).get("date_origin"))
    for h,entry in entries.items():
        previous_date=entry.get("generated_ms")
        if h in original_times:
            entry["generated_ms"]=original_times[h]
            entry["date_origin"]="Generated"
        elif h in authored_times:
            entry["generated_ms"]=previous_date if entry.get("date_origin")=="Rendered" else authored_times[h]
            entry["date_origin"]="Rendered"
        elif previous_date is None:
            target=out/entry["file"]
            if not target.is_file():continue
            stamp=target.stat()
            entry["generated_ms"]=getattr(stamp,"st_birthtime_ns",stamp.st_mtime_ns)//1_000_000
            entry["date_origin"]="Archived"
        # File Explorer's Date modified should agree with the gallery, including
        # photos copied long after generation. Preserve locally edited copies.
        target=out/entry["file"]
        stamp=target.stat()
        if stamp.st_mtime_ns//1_000_000!=entry["generated_ms"] and digest(target)==h:
            os.utime(target,ns=(stamp.st_atime_ns,entry["generated_ms"]*1_000_000))
    records=sorted(entries.values(),key=lambda r:(r.get("generated_ms") is None,-(r.get("generated_ms") or 0),r["title"],r["id"]))
    if len({r["id"] for r in records})!=len(records):
        raise ValueError("Two image identifiers collide")
    manifest.write_text(json.dumps(records,indent=2,ensure_ascii=False)+"\n",encoding="utf8")
    esc=html.escape
    options="".join(f'<option>{esc(k)}</option>' for k in sorted({r["group"] for r in records}))
    cards=[]
    for r in records:
        dest=quote(r["file"])
        desc=esc(r["title"])
        group=esc(r["group"])
        status=esc(r["status"])
        uid=r["id"]
        stamp=r.get("generated_ms")
        if stamp is None:
            date="<small>Generation date unavailable</small>"
        else:
            utc=datetime.fromtimestamp(stamp/1000,tz=timezone.utc)
            date=f'<time data-origin="{esc(r.get("date_origin") or "Generated")}" datetime="{utc.isoformat(timespec="milliseconds")}">{utc:%Y-%m-%d %H:%M} UTC</time>'
        subjects=r.get("subjects",[])
        panel=""
        if subjects:
            rows=[]
            for s in subjects:
                where=f' ({esc(s["position"])})' if s["position"] else ""
                state="Earlier design · " if s["revision"] else ""
                rows.append(f'<li><b>{esc(s["title"])}</b>{where}<br>{state}{esc(s["note"])}</li>')
            panel=f'<details><summary>Subjects in this image ({len(subjects)})</summary><ul>{"".join(rows)}</ul></details>'
        cards.append(f'<article data-group="{group}" data-generated="{stamp if stamp is not None else ""}" id="{uid}"><a href="{dest}" title="Open full resolution"><img loading="lazy" src="{quote(r["thumb"])}" alt="{desc}"></a><div><span>{group} · {status}</span><h2><a href="{dest}">{desc}</a></h2>{date}<button title="Copy image ID" data-copy="{uid}">{uid}</button>{panel}</div></article>')
    tpl=(Path(__file__).with_name("art-review-template.html")).read_text(encoding="utf8")
    page=tpl.replace("{{count}}",str(len(records))).replace("{{options}}",options).replace("{{cards}}","\n".join(cards))
    (out/"START HERE.html").write_text(page,encoding="utf8")
    print(f"{len(records)} unique images in {out}")

if __name__=="__main__":
    parser=argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--output",type=Path,default=ROOT/"Gameplay Art Review")
    parser.add_argument("--originals",action="append",nargs=2,default=[],metavar=("GROUP","DIRECTORY"))
    args=parser.parse_args()
    publish(args.output,[(group,Path(path)) for group,path in args.originals])
