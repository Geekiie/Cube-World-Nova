"""Compare the counted fieldcraft additions with a mounted baseline and reproduce the art."""
import argparse
import csv
import hashlib
import json
import re
import sqlite3
import struct
import sys
import tempfile
import xml.etree.ElementTree as ET
from collections import Counter
from contextlib import closing
from pathlib import Path

from fieldcraft_models import generate

ROOT = Path(__file__).resolve().parents[1]
sys.path.insert(0, str(ROOT / "tests"))
from fieldcraft_assets import audit, display_name, rows
from fieldcraft_ledger import reconciled


def sha(data):
    return hashlib.sha256(data).hexdigest()


def labels(values):
    return {" ".join(value.casefold().split()) for value in values if value}


def transform(data, offsets, encode):
    value = bytearray(data)
    size = len(value)
    order = range(size) if encode else range(size - 1, -1, -1)
    inverse = bytes(255 - i for i in range(256))
    if encode:
        value = value.translate(inverse)
    for i in order:
        j = (i + offsets[i % len(offsets)]) % size
        value[i], value[j] = value[j], value[i]
    return bytes(value if encode else value.translate(inverse))


def baseline(args, counted_names):
    installation = args.installation
    binary_receipt = json.loads((installation / "nova/engine-pack/build-sha256.json").read_text("utf8"))
    # Installed binaries are the authority. Match exact English UI literals with
    # the composite source, loose mods and both native encodings in the binaries.
    found = {}
    files = {}
    def record(label, data, tokens):
        files[label] = sha(data)
        for name in counted_names & labels(tokens):
            found.setdefault(name, []).append(label)

    for rel in ("NovaCube.exe", "NovaServer.exe"):
        data = (installation / rel).read_bytes()
        assert sha(data) == binary_receipt["../../" + rel], rel
    code = {}
    for root in (args.alpha, args.baseline_overlay):
        for component in ("src", "include", "nova-engine"):
            for path in (root / component).rglob("*"):
                if path.suffix in {".cpp", ".h", ".inl", ".c", ".hpp"}:
                    code[path.relative_to(root).as_posix()] = path
    texts = {("engine/" + name): path for name, path in code.items()}
    loose = Counter()
    loose_hashes = set()
    old_keys = set()
    native = [installation / "NovaCube.exe", installation / "NovaServer.exe"]
    for path in (installation / "mods").rglob("*"):
        if not path.is_file():
            continue
        if path.suffix.lower() == ".cub":
            loose[path.relative_to(installation / "mods").parts[0]] += 1
            old_keys.add(path.name.casefold())
            digest=sha(path.read_bytes())
            loose_hashes.add(digest)
            files[path.relative_to(installation).as_posix()]=digest
        elif path.suffix in {".lua", ".cpp", ".h", ".json", ".xml"}:
            texts[path.relative_to(installation).as_posix()] = path
        elif path.suffix == ".dll":
            native.append(path)
    for label, path in sorted(texts.items()):
        data = path.read_bytes()
        tokens = re.findall(r'''["']([^"'\r\n]+)["']''', data.decode("utf8", errors="replace"))
        # Double-quoted possessives and single-quoted Lua literals each need a
        # separate pass to preserve names such as Coiler's Mantle.
        tokens += re.findall(r'"([^"\r\n]+)"', data.decode("utf8", errors="replace"))
        record(label, data, map(display_name,tokens))
    for path in native:
        data = path.read_bytes()
        narrow = re.findall(rb"[ -~\x80-\xff]{3,}", data)
        tokens = [s.decode(codec,errors="replace") for s in narrow for codec in ("utf8","cp1252")]
        wide = re.findall(rb"(?:[ -~\xa0-\xff]\x00){3,}", data)
        tokens.extend(s.decode("utf-16le") for s in wide)
        record(path.relative_to(installation).as_posix(), data, tokens)

    cpp = code["src/cube/Database.cpp"].read_text("utf8")
    offsets = [int(n) for n in re.search(r"kScrambleOffsets\[44\]\s*=\s*\{([^}]+)", cpp)[1].split(",")]
    assert len(offsets) == 44 and transform(transform(b"native model", offsets, True), offsets, False) == b"native model"
    packed_hashes = set()
    counts = {}
    for database in ("data1.db", "data4.db"):
        path = installation / database
        files[database] = sha(path.read_bytes())
        uri = path.resolve().as_uri() + "?mode=ro&immutable=1"
        with closing(sqlite3.connect(uri, uri=True)) as db:
            counts[database] = 0
            for key, value in db.execute("SELECT key,value FROM blobs ORDER BY key"):
                if database == "data1.db" and key.lower().endswith(".cub"):
                    counts[database] += 1
                    old_keys.add(key.casefold())
                    packed_hashes.add(sha(value))
                if key == "dict_en.xml":
                    contents = transform(value, offsets, False)
                    nodes = list(ET.fromstring(contents).iter())
                    counts[database] += len(nodes)
                    terms = [node.text for node in nodes if node.text]
                    terms += [v for node in nodes for v in node.attrib.values()]
                    record(database + "/" + key, contents, terms)
    signature = sha(json.dumps(files, sort_keys=True, separators=(",", ":")).encode("utf8"))
    return found, old_keys, loose_hashes, packed_hashes, offsets, {
        "source_and_installed_text_files": len(texts), "mounted_native_binaries": len(native),
        "composite_and_runtime_inputs_sha256": signature, "loose_CUBs_per_owner": dict(sorted(loose.items())),
        "owned_Alpha_CUB_keys": counts["data1.db"], "native_English_dictionary_nodes": counts["data4.db"],
        "shipped_binaries": {key: binary_receipt["../../" + key] for key in ("NovaCube.exe", "NovaServer.exe")},
    }


def inspect(args):
    evidence = ROOT / "verification"
    fauna = rows(evidence / "fieldcraft-catalog.csv")
    items = rows(evidence / "fieldcraft-items.csv")
    shelves = args.engine/"include/cube/MineCounter.h"
    if shelves.is_file() and "StockLine goods[Samples]" in shelves.read_text("utf8"):
        assert items==reconciled(args.engine,evidence), "Run tools/fieldcraft_ledger.py against the composed source"
    audit(args.engine, args.models, evidence)
    native_header = (args.engine / "include/cube/FieldcraftCatalog.h").read_text("utf8")
    for key, start, end in (("herbs", 100, 110), ("pairGoods", 210, 260)):
        values = re.search(r"\b" + key + r"\[\]\s*=\s*\{([^}]+)", native_header)[1]
        assert list(map(display_name,re.findall(r'L"([^"]+)"', values))) == [it["Item"] for it in items[start:end]]
    rules = (args.engine / "src/cube/Fieldcraft.cpp").read_text("utf8")
    families = re.search(r"\bpatterns\[\]\s*=\s*\{(.*?)\};", rules, re.S)[1]
    forms = re.findall(r"\{ItemCategory(\w+),(\w+),\w+,Workstation(\w+)\}", families)
    uses = {"WeaponDagger":"Dagger","WeaponShield":"Shield","Feet":"Boots","Neck":"Necklace",
            "WeaponMace":"Mace","ConsumablePumpkinMuffin":"Meal","WeaponBoomerang":"Boomerang",
            "ConsumableFocusDraught":"Focus draught","Hands":"Gloves","Ring":"Ring",
            "Chest":"Cuirass","Shoulder":"Mantle","ConsumableGinsengSoup":"Soup","ConsumableVigorTonic":"Vigor tonic"}
    assert len(forms) == 15
    for i, row in enumerate(items):
        assert row["Model"] == f"nf-item-{i:03d}.cub" and row["Quantity"] == "1"
        if i < 100:
            assert row["Source"] == "Defeat " + fauna[i]["Species"] + " in " + fauna[i]["Habitat"]
        elif i < 110:
            assert row["Source"] == "Harvest a visible sprig in " + fauna[10*(i-100)]["Habitat"]
        else:
            pair = i >= 210
            first = 2*(i-210) if pair else i-110
            expected = ["1 " + items[first]["Item"]]
            if pair:
                expected.append("1 " + items[first+1]["Item"])
            expected.append(f"{2 if pair else 1} " + items[100+first//10]["Item"])
            assert row["Source"] == "; ".join(expected), row
            category, item, station = forms[10+(i-210)%5 if pair else (i-110)%10]
            assert row["Station"] == station and row["Use"] == uses[category if item=="0" else item], row
    entries = [("Species", r["Index"], r["Species"], r["Encounter model"]) for r in fauna]
    entries += [("Item", r["Index"], r["Item"], r["Model"]) for r in items]
    names = labels(e[2] for e in entries)
    assert len(names) == len(entries)
    matches, old_keys, loose_hashes, archive_hashes, offsets, base = baseline(args, names)
    sheets = []
    shapes = {}
    with tempfile.TemporaryDirectory(prefix="nova-fieldcraft-redraw-") as temp:
        redraw = Path(temp)
        generate(redraw)
        assert {p.name for p in redraw.iterdir()} == {e[-1] for e in entries}
        for kind, index, name, model in entries:
            data = (args.models / model).read_bytes()
            assert (redraw / model).read_bytes() == data, "Pack differs from art recipe: " + model
            assert name.casefold() not in matches, (name, matches.get(name.casefold()))
            assert model.casefold() not in old_keys, model
            assert sha(data) not in loose_hashes and sha(transform(data, offsets, True)) not in archive_hashes, model
            w, d, h = struct.unpack_from("<3i", data)
            mask = bytes(any(data[i:i+3]) for i in range(12, len(data), 3))
            if kind == "Species":
                shapes[name] = int.from_bytes(mask, "little")
            sheets.append((kind, index, name, model, f"{w}x{d}x{h}", sum(mask), sha(data), sha(mask)))
    pairs = [(name, other, (a&b).bit_count()/(a|b).bit_count()) for name,a in shapes.items()
             for other,b in shapes.items() if name < other]
    closest = max(pairs, key=lambda p:p[2])
    moves = {r["Species"]: (r["Alpha animation rig"], r["Tactic"]) for r in fauna}
    shared = [p for p in pairs if moves[p[0]] == moves[p[1]]]
    close_shared = max(shared, key=lambda p:p[2])
    summary = {
        "baseline": base, "reproduced_models": len(sheets), "registered_species":len(fauna),
        "registered_items":len(items), "occupied_encounter_masks":len(set(shapes.values())),
        "original_animation_rigs":len({r["Alpha animation rig"] for r in fauna}),
        "encounter_habitats":dict(Counter(r["Habitat"] for r in fauna)),
        "attack_shapes":dict(Counter(r["Tactic"] for r in fauna)),
        "recipes":dict(Counter(r["Station"] for r in items if r["Station"])),
        "closest_attachment_occupancy_pair":{"a":closest[0],"b":closest[1],"jaccard":round(closest[2],5)},
        "same_rig_and_attack_pairs":len(shared),
        "closest_same_rig_and_attack":{"a":close_shared[0],"b":close_shared[1],"jaccard":round(close_shared[2],5)},
        "candidate_inputs_sha256": {p.name: sha(p.read_bytes()) for p in (
            args.engine / "src/cube/Fieldcraft.cpp", args.engine / "include/cube/FieldcraftCatalog.h",
            ROOT / "tools/fieldcraft_models.py", ROOT / "tools/fieldcraft_anatomy.py",
            ROOT / "tools/field_wares.py", ROOT / "tools/field_specimens.py",
            ROOT / "tools/field_crests.py", ROOT / "tools/field_voxels.py",
            evidence / "fieldcraft-catalog.csv", evidence / "fieldcraft-items.csv")},
    }
    if args.receipts:
        args.receipts.mkdir(parents=True, exist_ok=True)
        with (args.receipts / "model-identities.csv").open("w", newline="", encoding="utf8") as f:
            writer = csv.writer(f, lineterminator="\n")
            writer.writerow(("Kind","Index","Name","Mounted filename","Dimensions","Occupied voxels","CUB SHA256","Occupancy SHA256"))
            writer.writerows(sheets)
        (args.receipts / "reconciliation.json").write_text(json.dumps(summary, indent=2)+"\n", "utf8")
    print(json.dumps(summary, indent=2))


if __name__ == "__main__":
    cli = argparse.ArgumentParser(description=__doc__)
    cli.add_argument("--installation", required=True, type=Path, help="Earlier mounted Nova installation")
    cli.add_argument("--alpha", required=True, type=Path, help="Unmodified Alpha source")
    cli.add_argument("--baseline-overlay", required=True, type=Path, help="Composed earlier Nova source overlay")
    cli.add_argument("--engine", required=True, type=Path, help="Composed candidate source")
    cli.add_argument("--models", required=True, type=Path, help="Mounted candidate fieldcraft models directory")
    cli.add_argument("--receipts", type=Path, help="Optional output directory for the identity manifest and measurements")
    inspect(cli.parse_args())
