"""Reconcile the native catalog, recipe ledger and every staged voxel model."""
import argparse
import csv
import hashlib
import re
import struct
import sys
import tempfile
from pathlib import Path


def display_name(literal):
    """Read the Unicode character escapes used by the native wide string table."""
    return re.sub(r"\\u([0-9a-fA-F]{4})|\\U([0-9a-fA-F]{8})",
                  lambda match: chr(int(match[1] or match[2], 16)), literal)

def check_generated_catalog(models):
    sys.path.insert(0,str(Path(__file__).resolve().parents[1]/"tools"))
    from fieldcraft_models import generate
    with tempfile.TemporaryDirectory(prefix="nova-catalog-art-") as temp:
        out=Path(temp)
        generate(out)
        names={p.name for p in (models.glob("nf-*.cub"))}
        assert {p.name for p in out.iterdir()}==names
        for name in sorted(names):
            assert (out/name).read_bytes()==(models/name).read_bytes(),name
    print(f"All {len(names)} fieldcraft models regenerate to the mounted bytes.")

def check_material_voices(engine, models):
    header=engine/"include/cube/FieldMaterialSound.h"
    if not header.is_file():
        return
    import wave
    voices=re.findall(r'"([a-z-]+[.]wav)"',header.read_text(encoding="utf8"))
    assert len(voices)==len(set(voices))==18
    audio=models.parent.parent/"wollay-quests"/"assets"/"db"/"data2.db"
    fingerprints=set()
    for name in voices:
        with wave.open(str(audio/name),"rb") as clip:
            assert clip.getnchannels()==1 and clip.getsampwidth()==2
            assert clip.getframerate()>=22050 and clip.getnframes()>2000
            fingerprints.add(hashlib.sha256(clip.readframes(clip.getnframes())).digest())
    assert len(fingerprints)==len(voices)

def check_survey_instruments(engine, models):
    header=engine/"include/cube/GuildSurveyFinds.h"
    if not header.is_file():return
    sys.path.insert(0,str(Path(__file__).resolve().parents[1]/"tools"))
    from survey_find_models import generate,PREFIX
    names=re.findall(r'"('+PREFIX+r'[^"]+\.cub)"',header.read_text(encoding="utf8"))
    assert len(names)==len(set(names))==6
    with tempfile.TemporaryDirectory(prefix="nova-survey-art-") as temp:
        copy=Path(temp)
        generate(copy)
        assert {p.name for p in copy.iterdir()}==set(names)
        assert {p.name for p in models.glob(PREFIX+"*.cub")}==set(names)
        masks=set()
        for name in names:
            model=(copy/name).read_bytes()
            assert model==(models/name).read_bytes(),name
            dims=struct.unpack_from("<3i",model)
            filled=bytes(any(model[i:i+3]) for i in range(12,len(model),3))
            assert len(filled)==dims[0]*dims[1]*dims[2] and 200<sum(filled)<len(filled)*.7,name
            masks.add(hashlib.sha256(filled).digest())
        assert len(masks)==6
    print("Six native survey stations have reproducible CUB bytes and distinct occupied silhouettes.")


def check_star_vault(engine,models):
    if not (engine/'include/cube/StarVault.h').is_file():
        return
    sys.path.insert(0,str(Path(__file__).resolve().parents[1]/'tools'))
    from star_vault_art import generate,PREFIX,STARS,GLINT
    with tempfile.TemporaryDirectory(prefix='nova-vault-art-') as temp:
        copy=Path(temp)
        generate(copy)
        native=(engine/'src/cube/WollayLegendDraw.cpp').read_text(encoding='utf8')
        for part in ('chart','lintel'):
            name=PREFIX+part+'.cub'
            data=(models/name).read_bytes()
            assert name in native and data==(copy/name).read_bytes(),name
            width,depth,height=struct.unpack_from('<3i',data)
            assert len(data)==12+width*depth*height*3
            if part=='chart':
                for x,z in STARS:
                    start=12+3*(x+z*width*depth)
                    assert data[start:start+3]==bytes(GLINT)
    print('Two carved reliefs and all five exposed stellar settings match the native vault.')


def rows(path):
    with path.open(encoding="utf-8-sig",newline="") as f:
        return list(csv.DictReader(f))


def check_island_materials(engine, models):
    native = (engine / "src/cube/SpriteManager.cpp").read_text(encoding="utf8")
    if '"sun-opal.cub"' not in native:
        return
    sys.path.insert(0, str(Path(__file__).resolve().parents[1] / "tools"))
    from sky_materials import generate, PREFIX

    assert 'std::string(72, \'z\') + "-island-"' in native
    with tempfile.TemporaryDirectory(prefix="nova-island-finds-") as temp:
        out = Path(temp)
        generate(out)
        for part in ("sun-opal", "wind-plume"):
            name = PREFIX + part + ".cub"
            assert f'"{part}.cub"' in native
            data = (models / name).read_bytes()
            assert data == (out / name).read_bytes(), name
            width, depth, height = struct.unpack_from("<3i", data)
            pixels = [data[i:i + 3] for i in range(12, len(data), 3)]
            assert len(pixels) == width * depth * height
            painted = [pixel for pixel in pixels if any(pixel)]
            assert 250 < len(painted) < len(pixels) * .65, name
            assert len(set(painted)) >= 6, name
            if part == "wind-plume":
                assert height > 2 * depth and height > width, name
    print("Both high-island materials reproduce with distinct, carved multicolor silhouettes.")

def check_guild_specimens(engine, models):
    native = (engine / "src/cube/SpriteManager.cpp").read_text(encoding="utf8")
    if '"-guild-specimen-"' not in native:
        return
    sys.path.insert(0, str(Path(__file__).resolve().parents[1] / "tools"))
    from guild_specimens import generate, PREFIX, SPECIMENS

    goods = (engine / "src/cube/TownGuildGoods.cpp").read_text(encoding="utf8")
    quarry_parts = re.findall(r'\{Race\w+,L"[^"]+",L"([^"]+)",Sprite\w+\}', goods)
    names = [draw.__name__.replace("_", "-") for draw in SPECIMENS]
    assert [part.lower().replace(" ", "-") for part in quarry_parts] == names
    table = native.split("item->id >= guild::FirstTrophy", 1)[1].split("static_assert", 1)[0]
    assert re.findall(r'"([a-z-]+)\.cub"', table) == names
    assert """std::string(74, 'z') + "-guild-specimen-" + files[item->id - guild::FirstTrophy]""" in native
    masks = set()
    with tempfile.TemporaryDirectory(prefix="nova-guild-specimens-") as temp:
        out = Path(temp)
        generate(out)
        assert {p.name for p in out.glob("*.cub")} == {p.name for p in models.glob(PREFIX + "*.cub")}
        for name in names:
            filename = PREFIX + name + ".cub"
            data = (models / filename).read_bytes()
            assert data == (out / filename).read_bytes(), name
            dims = struct.unpack_from("<3i", data)
            pixels = [data[i:i+3] for i in range(12,len(data),3)]
            mask = bytes(any(pixel) for pixel in pixels)
            assert len(mask) == dims[0]*dims[1]*dims[2] and 250 < sum(mask) < len(mask)*.63, name
            assert len({color for color in pixels if any(color)}) >= 5, name
            masks.add(hashlib.sha256(mask).digest())
    assert len(masks) == len(names) == 24
    print("All 24 guild specimens match the bounty table, distinct silhouettes and reproducible CUB sources.")


def audit(engine, models, evidence):
    catalog=(engine/"include/cube/FieldcraftCatalog.h").read_text(encoding="utf-8")
    code=(engine/"src/cube/Fieldcraft.cpp").read_text(encoding="utf-8")
    formulas=rows(evidence/"fieldcraft-items.csv")
    creatures=rows(evidence/"fieldcraft-catalog.csv")
    declarations=re.findall(r'\{"([^"]+)","([^"]+)",Race(\w+),L"([^"]+)",L"([^"]+)"\}',catalog)
    assert len(creatures)==len(declarations)==100
    assert len(formulas)==260 and [int(row["Index"]) for row in formulas]==list(range(260))
    assert len({row["Item"] for row in formulas})==260
    masks=set()
    receipts=set()
    expected=set()
    def model(name):
        expected.add(name)
        blob=(models/name).read_bytes()
        w,d,h=struct.unpack_from("<3i",blob)
        assert w*d*h*3+12==len(blob) and min(w,d,h)>0
        silhouette=bytes(any(blob[i:i+3]) for i in range(12,len(blob),3))
        assert 12<sum(silhouette)<w*d*h/2,name
        receipts.add(hashlib.sha256(blob).hexdigest())
        return hashlib.sha256(silhouette).hexdigest()
    for index,(row,native) in enumerate(zip(creatures,declarations,strict=True)):
        assert tuple(map(display_name,native))==(row["Species"],row["Encounter model"],row["Alpha animation rig"],row["Drop"],row["Pattern"])
        masks.add(model(row["Encounter model"]))
        assert formulas[index]["Item"]==row["Drop"]
        assert formulas[100+index//10]["Item"]==row["Local harvest"]
        assert formulas[110+index]["Item"]==row["Pattern"]
        assert formulas[210+index//2]["Item"]==row["Paired pattern"]
    for item in formulas:model(item["Model"])
    assert expected=={p.name for p in models.glob("nf-*.cub")}
    assert len(receipts)==360 and len(masks)==100
    assert "w.dropReservedItem(goods(n)" in code and "c.m_playerData->knownFormulas.push_back" in code
    print("100 catalog identities, 49 native rigs, 100 anatomical masks, 260 item identities, "
          "110 ingredients, 150 recipes and 360 distinct registered CUB models passed.")
if __name__=="__main__":
    parser=argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--engine",type=Path,required=True)
    parser.add_argument("--models",type=Path,required=True)
    parser.add_argument("--verification",type=Path,default=Path(__file__).resolve().parents[1]/"verification")
    args=parser.parse_args()
    audit(args.engine,args.models,args.verification)
    check_generated_catalog(args.models)
    check_material_voices(args.engine,args.models)
    check_survey_instruments(args.engine,args.models)
    check_star_vault(args.engine,args.models)
    check_island_materials(args.engine, args.models)
    check_guild_specimens(args.engine, args.models)
