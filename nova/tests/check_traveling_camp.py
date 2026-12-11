"""Exercise the native camp ledger, cargo, regional recipes and physical prop layout in an x86 developer prompt."""
import argparse
from pathlib import Path
import subprocess
import tempfile


def check(composed, alpha):
    source = (composed / "src/cube/TravelCamp.cpp").read_text(encoding="utf-8")
    ledger = source[source.index("using CampOwnerSeal"):source.index("CampOwnerSeal caller")]
    read = source[source.index("bool readCamps("):source.index("bool saveCamps(")]
    layout_end="using Point =" if "bool overlapsCamper(" in source else "bool fits("
    layout = source[source.index("struct Prop"):source.index(layout_end)]
    items = source[source.index("bool storeItem("):source.index("void release(")]
    if "bool teaHerb(" in source:
        recipes=source[source.index("bool teaHerb("):source.index("int offering(")]
        items=recipes+items
    fixture = Path(__file__).with_name("traveling_camp.cpp").resolve()
    with tempfile.TemporaryDirectory(prefix="nova-camp-") as temp:
        work = Path(temp)
        (work / "camp_methods.inc").write_text(ledger + read + layout + items, encoding="utf-8")
        exe = work / "traveling-camp.exe"
        includes = [work, composed / "include", alpha / "include", alpha / "plasma/include"]
        display_flags=["/DTEST_SOUVENIR_DISPLAY"] if "campDisplayState(" in source else []
        subprocess.run(["cl", "/nologo", "/std:c++17", "/EHsc", "/DNOMINMAX", "/UNDEBUG",
                        *display_flags, *("/I" + str(p) for p in includes), str(fixture), "/Fe:" + str(exe)],
                       cwd=work, check=True)
        subprocess.run([str(exe)], cwd=work, check=True)


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--composed", type=Path, required=True)
    parser.add_argument("--alpha", type=Path, required=True)
    args = parser.parse_args()
    check(args.composed.resolve(), args.alpha.resolve())

