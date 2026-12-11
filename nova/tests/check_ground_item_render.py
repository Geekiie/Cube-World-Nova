"""Exercise the production ground-item selection loop without a game window or renderer."""
import argparse
from pathlib import Path
import subprocess
import tempfile


def selection_loop(source):
    lookup = source.index("m_world.m_spriteManager.itemSprite(&item->item)")
    start = source.rindex("int index = -1;", 0, lookup)
    # The fixture observes which items reach the first access to sprite geometry.
    geometry = source.index("float radius =", lookup)
    return source[start:geometry]


def check(composed, alpha):
    source = composed / "src/cube"
    render = (source / "GameControllerRender.cpp").read_text(encoding="utf-8")
    resolver = (source / "SpriteManager.cpp").read_text(encoding="utf-8")
    material = resolver[resolver.index("case ItemCategoryMaterial:"):resolver.index("case ItemCategoryCube:")]
    heights = (source / "WollayHeights.cpp").read_text(encoding="utf-8")
    gather = heights[heights.index("void gather("):heights.index("\n}", heights.index("void gather(")) + 2]
    voices = (source / "WollayOldVoices.cpp").read_text(encoding="utf-8")
    placement = voices[voices.index("bool inside("):voices.index("int grade(")]
    artifact_start = voices.index("void artifact(")
    artifact = voices[artifact_start:voices.index("\n}", artifact_start) + 2]
    fixture = Path(__file__).with_name("ground_item_render.cpp").resolve()
    with tempfile.TemporaryDirectory(prefix="nova-ground-items-") as temp:
        work = Path(temp)
        (work / "ground_item_selection.inc").write_text(selection_loop(render), encoding="utf-8")
        (work / "material_sprites.inc").write_text(material, encoding="utf-8")
        art = (composed / "include/cube/WollayFishArt.h").read_text(encoding="utf-8")
        part = art.index("inline int fishPart(")
        (work / "fish_part.inc").write_text(art[part:art.index("\n}", part) + 2], encoding="utf-8")
        (work / "generated_items.inc").write_text(gather + "\n" + placement + artifact, encoding="utf-8")
        exe = work / "ground-item-check.exe"
        includes = [work, composed / "include", alpha / "include", alpha / "plasma/include"]
        subprocess.run(["cl", "/nologo", "/std:c++17", "/EHsc", "/DNOMINMAX", "/UNDEBUG",
                        *("/I" + str(path) for path in includes),
                        str(fixture), "/Fe:" + str(exe)], cwd=work, check=True)
        subprocess.run([str(exe)], cwd=work, check=True)


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--composed", type=Path, required=True)
    parser.add_argument("--alpha", type=Path, required=True)
    args = parser.parse_args()
    check(args.composed.resolve(), args.alpha.resolve())
