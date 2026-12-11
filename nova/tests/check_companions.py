"""Run all four slime outcomes and their production joint actions in an x86 developer prompt."""
import argparse
from pathlib import Path
import subprocess
import tempfile


def check(composed, alpha):
    updates = (composed / "src/cube/WorldUpdate.cpp").read_text(encoding="utf-8")
    start = updates.index("static void bondedAction(")
    end = updates.index("\n}", start) + 2
    fixture = Path(__file__).with_name("companions.cpp").resolve()
    with tempfile.TemporaryDirectory(prefix="nova-companions-") as temporary:
        work = Path(temporary)
        methods = updates[start:end]
        if "static Creature *sharedOpponent(" in updates:
            opponent = updates.index("static Creature *sharedOpponent(")
            methods = updates[opponent:updates.index("\n}", opponent) + 2] + "\n" + methods
        (work / "companion_action.inc").write_text(methods, encoding="utf-8")
        exe = work / "companions.exe"
        includes = [work, composed / "include", alpha / "include", alpha / "plasma/include"]
        bond_header = (composed / "include/cube/LivingCompanions.h").read_text(encoding="utf-8")
        version = ["/DFIXTURE_HAS_ORIGINS"] if "carriesOrigin(" in bond_header else []
        if "followTracks(" in bond_header:
            version.append("/DFIXTURE_HAS_TRAILS")
        subprocess.run(["cl", *version, "/nologo", "/std:c++17", "/EHsc", "/DNOMINMAX", "/UNDEBUG",
                        *("/I" + str(p) for p in includes), str(fixture), "/Fe:" + str(exe)],
                       cwd=work, check=True)
        subprocess.run([str(exe)], cwd=work, check=True)


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--composed", type=Path, required=True)
    parser.add_argument("--alpha", type=Path, required=True)
    args = parser.parse_args()
    check(args.composed.resolve(), args.alpha.resolve())
