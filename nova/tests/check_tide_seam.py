"""Exercise the actual Riven seam carver with the engine's block columns."""
import argparse
from pathlib import Path
import struct
import subprocess
import tempfile


def check(source, models):
    caves = (source / "src/cube/WollayCaves.cpp").read_text()
    columns = caves[caves.index("using Color ="):caves.index("// Map the four sides")]
    carve = caves[caves.index("void carveTideSeam("):caves.index("void generateCaves(")]
    fixture = Path(__file__).with_name("tide_seam.cpp").resolve()
    data = []
    for suffix in ("buried", "brushed"):
        raw = (models / ("zzzzzzzzzzzz-tide-shell-" + suffix + ".cub")).read_bytes()
        assert struct.unpack_from("<III",raw) == (39,10,25)
        assert len(raw)==12+39*10*25*3
        voxels = [tuple(raw[p:p+3]) for p in range(12,len(raw),3)]
        assert sum(c!=(0,0,0) for c in voxels)>4000
        data.append(voxels)
    assert sum(a!=b for a,b in zip(*data))>350
    with tempfile.TemporaryDirectory(prefix="nova-tide-seam-") as temp:
        folder = Path(temp)
        (folder / "tide_carver.inc").write_text(columns + carve)
        exe = folder / "seam.exe"
        subprocess.run(["cl","/nologo","/std:c++17","/EHsc","/UNDEBUG",
                        "/I"+str(folder),"/I"+str(source/"include"),
                        "/I"+str(source/"plasma/include"),str(fixture),
                        str(source/"src/cube/Field.cpp"),"/Fe:"+str(exe)],
                       cwd=folder,check=True)
        subprocess.run([str(exe)],cwd=folder,check=True)


if __name__=="__main__":
    parser=argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--composed",type=Path,required=True)
    parser.add_argument("--models",type=Path,
                        default=Path(__file__).resolve().parents[1]/"additions/zz-nova-fieldcraft/models")
    args=parser.parse_args()
    check(args.composed.resolve(),args.models.resolve())
