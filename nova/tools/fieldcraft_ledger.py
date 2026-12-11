"""Reconcile mine shelves and dated field observations with the published item ledger."""
import argparse
import csv
import json
from pathlib import Path
import re
import tempfile


ROOT = Path(__file__).resolve().parents[1]
MARK = 0x4e460000
PENDING = "Production model, identity and acquisition or formula checked. Individual use in player hands pending."


def table(path, delimiter=","):
    with path.open(encoding="utf-8-sig", newline="") as stream:
        return list(csv.DictReader(stream, delimiter=delimiter))


def native_shelves(engine):
    folder = engine / "include/cube"
    header = (folder / "Fieldcraft.h").read_text("utf8")
    stock = (folder / "MineCounter.h").read_text("utf8")
    offsets = {key: int(value) for key, value in re.findall(r"\b(Herb|FirstPattern)=(\d+)", header)}
    declaration = re.search(r"\bStockLine goods\[Samples\]\s*=\s*\{(.*?)\};", stock, re.S)
    if not declaration:
        raise ValueError("The composed source does not declare the current MineCounter stock table.")
    entries = re.findall(r"\{\s*(?:fieldcraft::(\w+)\+?)?(\d*)\s*,\s*(\d+)\s*\}", declaration[1])
    if len(entries) != 4:
        raise ValueError("Inspect the stock table for a changed number or form of offers.")
    shelves = {}
    for theme in range(6):
        for kind, (constant, displacement, stride) in enumerate(entries):
            idx = (offsets[constant] if constant else 0) + int(displacement or 0) + int(stride) * theme
            if idx in shelves:
                raise ValueError(f"Overlapping fieldcraft counter entries at {idx}")
            shelves[idx] = (theme, kind)
    return shelves


def append(text, wording):
    if wording in text:
        return text
    text = text.rstrip()
    if text and text[-1] not in ".!?":
        text += "."
    return (text + " " + wording).strip()


def reconciled(engine, verification):
    ledger = table(verification / "fieldcraft-items.csv")
    fauna = table(verification / "fieldcraft-catalog.csv")
    if len(ledger) != 260 or [int(r["Index"]) for r in ledger] != list(range(260)):
        raise ValueError("Expected a contiguous fieldcraft catalogue through item 259.")
    shelves = native_shelves(engine)
    for idx, row in enumerate(ledger):
        # The alternate-source field also records independent Scar, Archive,
        # island and treasury sources. Rebuild only its mine purchase sentence.
        extra = re.sub(r"(?:^| )Buy (?:one|the prepared provision) from a [^.]+ provisioner\.", "", row["Other acquisition"]).strip()
        if idx in shelves:
            theme, kind = shelves[idx]
            habitat = fauna[theme * 10]["Habitat"]
            offer = "one" if kind in (0, 1) else "the prepared provision"
            extra = append(extra, f"Buy {offer} from a {habitat} provisioner.")
        row["Other acquisition"] = extra

    def add(idx, text):
        old = ledger[idx]["Status"]
        ledger[idx]["Status"] = append("" if old == PENDING else old, text)

    shops = verification / "2.2.0-pass-43/at-the-mine-counters/returning-with-wares"
    visited = [json.loads(line) for line in (shops/"the-six-native-transactions.ndjson").read_text("utf8").splitlines() if line]
    r43_floors = ("Prism Quarry", "Root Commons", "Brass Works", "Midnight Vault", "Cinder Exchange", "Stillwater Reach")
    provisioners = {visit["clerk"]["id"]: r43_floors[visit["floor"]-1] for visit in visited}
    for r in table(shops/"actual-native-transactions.tsv", "\t"):
        idx = int(r["modifier"]) - MARK
        if r["merchant_name"] != "Provisioner" or r["seed"] != "2015" or r["world"] != "alder":
            raise ValueError(f"Unexpected R43 receipt from {r['merchant_name']} in {r['world']}")
        action = r["kind"]
        if action == "purchase":
            # Join the purchase to the clerk witnessed in R43, even if a later
            # release changes its current stock or the depths of a new town.
            habitat = provisioners[r["merchant"]]
            add(idx, f"R43 Ash bought one at the {habitat} counter for {r['copper_price']} copper.")
        elif action == "sale-bag":
            add(idx, f"R43 Ash sold her bag copy to a provisioner for {r['copper_price']} copper.")
        else:
            raise ValueError(f"Unknown mine-counter action {action}")

    quarry = verification / "2.2.0-pass-52/two-fieldcraft-walks"
    def load(name):
        return json.loads((quarry / name).read_text("utf-8-sig"))

    def stock(records, key):
        return {row["index"]: row for row in records[key] if row["modifier"] == MARK + row["index"]}

    before = stock(load("cooked-stock.json"), "bag")
    closed = load("closed-stock.json")
    after = stock(closed, "bag")
    eating = [float(r["hp"]) for r in load("sitting-down-to-eat.json") if r["ability"] == "81"]
    if (before[115]["count"] != 1 or before[115]["name"] != ledger[115]["Item"] or
            115 in after or 115 not in stock(closed,"learned") or len(eating) < 2 or max(eating) <= min(eating)):
        raise ValueError("R52's cooked dish, native eating interval or retained recipe changed.")
    herb = table(quarry / "the-lapis-pickup.tsv", "\t")
    if len(herb) != 1 or int(herb[0]["modifier"]) - MARK != 100:
        raise ValueError("R52's gathered herb differs from the quarry ingredient.")
    ledger[115]["Status"] = re.sub(
        r"Learned from the Saltglass crystal roe\. Formula retained at normal exit\. (?:Cooking and eating await gameplay, seed|Seed) 2015 R21\.",
        "R21 Ash learned the formula from the crystal roe and retained it after closing.",
        ledger[115]["Status"])
    add(115,"R52 Ash cooked one rank-five meal at the quarry campfire, ate it with native ability 81 and retained its learned formula after closing.")
    add(5,"R52 Ash spent the R21 roe at the quarry campfire to cook Miner's Saltcakes.")
    add(100,"R52 Ash gathered the sprig in Prism Quarry and used it with crystal roe at the miners' fire.")

    ridge = load("the-warriors-wild-materials.json")
    if ridge["world"] != [2015,"alder"] or ridge["class"] != 1:
        raise ValueError("Unexpected warrior or world in the R52 materials record.")
    pickups = {int(r["modifier"]) - MARK for r in table(quarry / "the-warriors-pickups.tsv", "\t")}
    pack = stock(ridge, "bag")
    if not pickups <= pack.keys():
        raise ValueError("The warrior's closed bag is missing a reported physical pickup.")
    for idx in sorted(pickups):
        add(idx,"The R52 warrior picked this up on the dry ridge and retained it in her closed bag.")
    for idx, recipe in stock(ridge, "learned").items():
        if recipe["name"] != ledger[idx]["Item"]:
            raise ValueError(f"Mismatched R52 formula {idx}")
        add(idx,"The R52 warrior retained the learned formula in her closed save.")
    return ledger


def check_hosts(folder, ledger):
    for name in ("NovaCube.exe", "NovaServer.exe"):
        data = (folder / name).read_bytes()
        missing = [r["Item"] for r in ledger if (r["Item"] + "\0").encode("utf-16le") not in data]
        if missing:
            raise ValueError(f"{name} is missing {len(missing)} exact UTF-16 fieldcraft labels: {', '.join(missing)}")
        print(f"{name}: all {len(ledger)} fieldcraft names stored as exact UTF-16 display strings.")


def main():
    cli = argparse.ArgumentParser(description=__doc__)
    cli.add_argument("--engine", type=Path, required=True, help="Composed patch source")
    cli.add_argument("--verification", type=Path, default=ROOT/"verification")
    cli.add_argument("--hosts", type=Path, help="Also inspect this packaged NovaCube.exe and NovaServer.exe")
    cli.add_argument("--write", action="store_true", help="Write changed rows to the published ledger")
    args = cli.parse_args()
    file = args.verification / "fieldcraft-items.csv"
    old = table(file)
    new = reconciled(args.engine,args.verification)
    changed = [i for i,(before,after) in enumerate(zip(old,new)) if before != after]
    if changed and not args.write:
        raise ValueError(f"Fieldcraft ledger differs at {changed}. Run with --write to update.")
    if changed:
        with tempfile.NamedTemporaryFile("w", newline="", encoding="utf8", delete=False, dir=file.parent) as stream:
            writer = csv.DictWriter(stream, fieldnames=list(old[0]), lineterminator="\n")
            writer.writeheader()
            writer.writerows(new)
            staged = Path(stream.name)
        staged.replace(file)
    if args.hosts:
        check_hosts(args.hosts,new)
    print(f"Reconciled {len(new)} rows, {len(native_shelves(args.engine))} mine offers and the R43/R52 field records. Changed rows: {changed}")


if __name__ == "__main__":
    main()
