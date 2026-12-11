"""Compile the real legacy transitions and ledger decoder in a standalone x86 console fixture."""
import argparse
from pathlib import Path
import subprocess
import tempfile


def check(composed):
    source = (composed / "src/cube/LivingLegacy.cpp").read_text(encoding="utf-8")
    life = source[source.index("constexpr int Mark"):source.index("bool load(World")]
    if "const Life *regionalLoss(" in source:
        life += "\n#define HAS_REGIONAL_LOSS 1\n"+source[source.index("const Life *regionalLoss("):source.index("void stream(World")]
    if "LocalVigilReach" in source:
        life += "\n#define HAS_LOCAL_VIGIL 1\n"
    if "notebookReport(" in source:
        life += "\n#define HAS_NOTEBOOK_REPORT 1\n"
    fixture = Path(__file__).with_name("legacy.cpp").resolve()
    with tempfile.TemporaryDirectory(prefix="nova-life-") as temp:
        work = Path(temp)
        (work / "life_methods.inc").write_text(life, encoding="utf-8")
        exe = work / "life-fixture.exe"
        subprocess.run(["cl", "/nologo", "/std:c++17", "/EHsc", "/UNDEBUG",
                        "/I" + str(work), "/I" + str(composed / "include"), str(fixture),
                        "/Fe:" + str(exe)], cwd=work, check=True)
        subprocess.run([str(exe)], cwd=work, check=True)


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--composed", type=Path, required=True)
    check(parser.parse_args().composed.resolve())
