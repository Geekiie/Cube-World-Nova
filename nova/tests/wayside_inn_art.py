"""Check authored inn furniture and its actual native locator/owner on a mounted pack."""
import argparse
from pathlib import Path
import struct
import sys
import tempfile

sys.path.insert(0,str(Path(__file__).resolve().parents[1]/"tools"))
from wayside_inn_furnishings import PREFIX, generate


def check(mods):
    assets=mods/"zz-nova-fieldcraft"/"models"
    designs=(("walking-boots",(34,25,17)),("reading-desk",(42,31,28)),("stew-pot",(34,28,25)))
    with tempfile.TemporaryDirectory() as name:
        target=Path(name)
        generate(target)
        for model,dimensions in designs:
            file=PREFIX+model+".cub"
            packed=(assets/file).read_bytes()
            assert packed==(target/file).read_bytes(),file
            assert struct.unpack_from("<3i",packed)==dimensions
            w,d,h=dimensions
            vox=list(struct.iter_unpack("<3B",packed[12:]))
            assert len(vox)==w*d*h
            def color(x,y,z):return vox[x+w*(y+d*z)]
            if model=="walking-boots":
                # Open tops in two differently worn shafts; space between the boots.
                assert not any(color(8,8,12)) and not any(color(23,6,14))
                assert any(color(8,8,10)) and any(color(23,6,12))
                assert not any(color(16,10,8))
            elif model=="reading-desk":
                assert any(color(20,10,18)) and not any(color(20,10,22))
                assert any(color(20,24,22))
                assert any(color(13,8,4)) and any(color(20,22,8))
                assert any(c==(98,144,146) for c in vox) and any(c==(156,100,66) for c in vox)
            else:
                assert color(11,8,19)==(214,165,86)
                assert any(color(14,20,3)) and any(color(29,22,4))
                assert not any(color(3,12,17)) and any(color(1,12,17))


if __name__=="__main__":
    parser=argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--mods",type=Path,required=True)
    check(parser.parse_args().mods)
