"""Inventory text origins in a composed release and in its five owned Plasma interfaces."""
import argparse
import sqlite3
import xml.etree.ElementTree as ET
from collections import Counter
import csv
import hashlib
import json
from pathlib import Path
import re
import struct


SOURCES = {".cpp", ".c", ".h", ".hpp", ".inl", ".lua"}
FAMILIES = {
    "chat": r"\b(?:printMessage|typeCharacter|m_(?:outgoingChatQueue|chatMessages)\.push_back)\s*\(",
    "speech": r"\b(?:speakNearby|updateNearbySpeech|clearNearbySpeech|drawPhrase|drawDialog|talkTo|speak|listen_line|addDialog|addChoice|interaction_hint|interaction_focus)\s*\(|(?:dialog\w*|phrase\w*|\.front\(\))\s*(?:\.|->)write\s*\(",
    "writer": r"\b(?:setText|setCaption|addItemText|createTextShape|renderText|drawText|drawString|renderString|SetWindowTextW?|MessageBoxW?|SetDlgItemTextW?|caption|nova\.text)\s*\(|\bm_string(?:\.m_values\[[^\]]+\])?\s*=(?!=)",
    "UI technology": r"\b(?:readPlasmaFileIntoNode|beginTextDrawing|endTextDrawing|livingDeveloperHud)\s*\(|NOVA_DEVELOPER_HUD",
    "player input": r"\b(?:nova\.binding|nova\.on\(\s*[\"'](?:ui\.draw|input\.key|journal\.record)|m_chatWidget->handleKeyDown)\b",
    "log only": r"\b(?:nova\.log|(?:std::)?[wc]?(?:cout|cerr|clog)\s*<<|(?:std::)?(?:printf|wprintf|fprintf|fwprintf)|OutputDebugString[AW]?)\b",
}
MATCHES = {name: re.compile(pattern) for name, pattern in FAMILIES.items()}
BINDING = re.compile(r'\b(?:findNode|findWidget|createWidgetFromTemplate|readPlasmaFileIntoNode)\s*\(\s*L?"([^"]+)"')
LITERAL = re.compile(r'(?:L|u8)?"(?:\\.|[^"\\])*"|\x27(?:\\.|[^\x27\\])*\x27')
DATA_CALL = re.compile(r'\b(?:generateDialogs|generateQuest|missionText|applyItemName|setName|itemName|longName|displayName|nameFor|greeting|writeWords|markedLine|words|line|text|say)\s*\(')
UNITS = ("src", "include", "plasma/src", "plasma/include", "nova-engine")


def digest(path):
    return hashlib.sha256(path.read_bytes()).hexdigest()


def save_rows(path, fields, rows):
    with path.open("w", encoding="utf8", newline="") as out:
        data = csv.writer(out, delimiter="\t", lineterminator="\n")
        data.writerow(fields)
        data.writerows(rows)


def owned_templates(path):
    # Inspect only text-facing records of the interface loaded by GameController.
    # Chunk and ID semantics match ChunkStreamReader and PLXStreamReader.
    data = path.read_bytes()
    u32 = lambda p: struct.unpack_from("<I", data, p)[0]
    def string(p, size, wide=False):
        count = u32(p)
        n = count * (2 if wide else 1)
        if n+4 != size:
            raise ValueError((path.name, p, count, size))
        return data[p+4:p+4+n].decode("utf-16-le" if wide else "latin1").rstrip("\x00")

    key = 0x0003FFFFFFFFFFE5
    for c in b"PlasmaXGraphics":
        key = (31 * key+c) & 0xffffffffffffffff
    def dictionary_name(value):
        shift = (key & 0xffffffff) % len(value)
        result = bytearray(len(value))
        for i, v in enumerate(value):
            dest = (shift+i) % len(value)
            result[dest] = (v - ((key >> (8*(dest%8))) & 255)) & 255
        return result.decode("ascii")
    names = {}
    # Dictionary declarations may first occur inside texture or mesh blocks. Match
    # their exact structural signature and accept only native field-name characters.
    # Overlapping matches matter for an unaligned identifier after a zero payload.
    for m in re.finditer(rb"(?=\x00\x00\x00\x00)", data):
        p = m.start()
        if p+16>len(data): continue
        length, number, n = struct.unpack_from("<III", data, p+4)
        if not (1<=number<=65535 and 2<=n<128 and n+8==length and p+16+n<=len(data)): continue
        raw = data[p+16:p+16+n]
        try:
            name = raw.decode("ascii") if raw in (b"Seal", b"PlasmaGraphics") else dictionary_name(raw)
        except UnicodeDecodeError:
            continue
        if re.fullmatch(r"[A-Za-z][A-Za-z0-9_.]*", name):
            if number in names and names[number]!=name: raise ValueError((path.name, number, name))
            names[number] = name

    def chunks(start,end):
        q = start
        while q < end:
            number, size = struct.unpack_from("<II", data, q)
            if q+8+size>end: raise ValueError((path.name,q,end))
            if number: yield names[number], q+8, size
            q += 8+size
        assert q==end

    records = []
    for tag,p,n in chunks(0,len(data)):
        if tag not in {"TextShape","Widget","Button","ListWidget","Edit","ScrollButton","ScrollSlider","PopUpButton","Node"}: continue
        name, captions, font = "", [], ""
        for prop,off,size in chunks(p,p+n):
            if prop.endswith((".name",".wname")):
                name = string(off,size,prop.endswith(".wname"))
            elif prop=="Widget.caption":
                captions.append(string(off,size,True))
            elif prop=="TextShape.string":
                for k,fp,ns in chunks(off,off+size):
                    if k=="Attribute.frame": captions.append(string(fp,ns,True))
            elif prop in ("TextShape.fontName","TextShape.wfontName"):
                font=string(off,size,prop.endswith(".wfontName"))
            elif prop=="TextShape.font":
                for k,fp,ns in chunks(off,off+size):
                    if k in ("TextShape.font.fileName","TextShape.font.wfileName"): font=string(fp,ns,k.endswith(".wfileName"))
        records.append((path.name,p-8,tag,name," | ".join(t.replace("\r","").replace("\n"," / ") for t in captions),font))
    return records


def main():
    parser=argparse.ArgumentParser(description=__doc__)
    for arg in ("alpha","source","recipe","installed","owned","out"):
        parser.add_argument("--"+arg,type=Path,required=True)
    parser.add_argument("--launcher-source",type=Path,help="Launcher.cs from the matching reconstructed source archive")
    a=parser.parse_args()
    a.out.mkdir(parents=True,exist_ok=True)
    pack=json.loads((a.recipe/"pack.json").read_text(encoding="utf8"))
    roster={m["id"]:m for m in pack["mods"] if "path" in m}
    installed={p.parent.name for p in (a.installed/"mods").glob("*/mod.json")}
    if installed!=set(roster): raise ValueError(("mounted modules",sorted(installed^set(roster))))
    src={}
    for root in (a.alpha,a.source):
        for unit in UNITS:
            for p in (root/unit).rglob("*"):
                if p.suffix.lower() in SOURCES and p.is_file(): src["engine",p.relative_to(root).as_posix()]=p
    for name,m in roster.items():
        folder=a.recipe/m["path"]
        for p in folder.rglob("*"):
            if p.is_file() and p.suffix.lower() in SOURCES:
                rel=p.relative_to(folder)
                if p.suffix==".lua" and digest(p)!=digest(a.installed/"mods"/name/rel): raise ValueError(rel)
                src[name,rel.as_posix()]=p

    examples=a.installed/"nova/examples"
    example_ids=sorted(p.parent.name for p in examples.glob("*/mod.json"))
    for name in example_ids:
        for p in (examples/name).rglob("*"):
            if p.is_file() and p.suffix in SOURCES:
                src["unmounted-example/"+name,p.relative_to(examples/name).as_posix()]=p
    calls, bindings, inputs, providers, origins=[],[],[],[],[]
    for (owner,rel),p in sorted(src.items()):
        counts=Counter()
        inputs.append((owner,rel,digest(p)))
        comment="--" if p.suffix==".lua" else "//"
        literal_count=0
        for line,body in enumerate(p.read_text(encoding="utf-8-sig",errors="replace").splitlines(),1):
            body=body.strip()
            if not body or body.startswith((comment,"/*","* ")):continue
            quoted=LITERAL.findall(body)
            literal_count+=len(quoted)
            text_origins=[m for m in quoted if re.search(r"[A-Za-z]{2}",m)]
            if text_origins:
                # Literal candidates include gameplay vocabulary, names, paths and diagnostics.
                # Preserve the field address and a small preview without reprinting corpora.
                words=" | ".join(text_origins)
                origins.append((owner,rel,line,"literal",len(text_origins),words[:96]))
            for match in DATA_CALL.finditer(body):
                origins.append((owner,rel,line,"word or caption provider",1,match.group().strip()))
            for fam,rx in MATCHES.items():
                for match in rx.finditer(body):
                    counts[fam]+=1
                    calls.append((owner,rel,line,match.start()+1,fam,match.group(0).strip(),body))
            for val in BINDING.findall(body):
                bindings.append((owner,rel,line,val))
        if literal_count or counts:
            providers.append((owner,rel,literal_count,*[counts[k] for k in MATCHES]))
    templates=[]
    for file in sorted({name for *_,name in bindings if name.lower().endswith(".plx")}):
        p=a.owned/file;inputs.append(("owned-interface",file,digest(p)))
        templates.extend(owned_templates(p))

    for p in sorted(a.installed.glob("*.cmd")):
        if "NOVA_DEVELOPER_HUD" in p.read_text(errors="replace"): raise ValueError(("launcher overrides author opt-in",p.name))
        inputs.append(("stock-launcher",p.name,digest(p)))
    if a.launcher_source:
        code=a.launcher_source.read_text(encoding="utf-8-sig")
        if 'Directory.GetDirectories("mods")' not in code or 'NOVA_DEVELOPER_HUD' in code:
            raise ValueError("inspect this launcher's module resolution and author controls")
        inputs.append(("launcher-source","Launcher.cs",digest(a.launcher_source)))
    for file in ("Cube World Mod Launcher.exe","NovaCube.exe","NovaServer.exe","nova/engine-pack/build-sha256.json"):
        inputs.append(("matched-release",file,digest(a.installed/file)))
    db_path=a.owned/"data4.db"
    offsets_source=src["engine","src/cube/Database.cpp"].read_text(encoding="utf8")
    offsets=[int(value) for value in re.search(r"kScrambleOffsets\[\d+\]\s*=\s*\{([^}]+)",offsets_source).group(1).split(",")]
    db=sqlite3.connect(db_path.resolve().as_uri()+"?mode=ro&immutable=1",uri=True)
    entries=[]
    try:
        for key,packed in db.execute("select key,value from blobs where key like 'dict_%.xml' order by key"):
            clear=bytearray(packed)
            for i in reversed(range(len(clear))):
                at=(i+offsets[i%len(offsets)])%len(clear)
                clear[i],clear[at]=clear[at],clear[i]
            xml=ET.fromstring(bytes(255-c for c in clear))
            for elem in xml:
                entries.append((key,elem.tag,elem.get("key",""),"|".join(ch.tag for ch in elem)))
    finally:
        db.close()
    for file in ("data4.db","resource1.dat","resource2.dat","db.dat"):
        inputs.append(("owned-word-or-font-source",file,digest(a.owned/file)))
    save_rows(a.out/"dictionary-origins.tsv",("database entry","family","key","form tags"),entries)
    save_rows(a.out/"word-origins.tsv",("owner","file","line","candidate type","count","first 96 characters"),origins)
    save_rows(a.out/"call-sites.tsv",("owner","file","line","column in trimmed line","family","operation","source"),calls)
    save_rows(a.out/"template-bindings.tsv",("owner","file","line","template"),bindings)
    save_rows(a.out/"owned-interface.tsv",("file","offset","family","name","text frames or widget caption","font"),templates)
    save_rows(a.out/"source-files.tsv",("owner","file","quoted tokens",*MATCHES),providers)
    save_rows(a.out/"inputs.tsv",("owner","relative path","sha256"),inputs)
    manifest={"mounted":[{"id":i,"runtime native":[n["module"] for n in roster[i].get("native",[])],
                          "calls":dict(Counter(r[4] for r in calls if r[0]==i))} for i in sorted(roster)],
              "compiled pack entries without a mod folder":[m["id"] for m in pack["mods"] if "path" not in m],
              "unmounted SDK examples":example_ids,
              "dictionary records":dict(Counter((r[0]+"/"+r[1]) for r in entries)),
              "source files":len(src),"observed calls":len(calls),"native bindings":len(bindings),
              "owned templates":dict(Counter(row[2] for row in templates)),"input recipe sha256":digest(a.recipe/"pack.json")}
    (a.out/"summary.json").write_text(json.dumps(manifest,indent=2,ensure_ascii=False)+"\n",encoding="utf8")


if __name__=="__main__":
    main()
