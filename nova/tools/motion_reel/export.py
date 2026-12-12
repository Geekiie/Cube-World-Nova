"""Build the isolated pose sampler from the configured Cube translation unit settings."""
from pathlib import Path
import re, subprocess, argparse

root = Path(__file__).resolve().parents[3]
parser = argparse.ArgumentParser()
parser.add_argument('--build', type=Path, default=root / 'build-nova/obj')
parser.add_argument('--output', type=Path, default=root / 'build-nova/reel')
args = parser.parse_args()
ninja = (args.build / 'build.ninja').read_text(encoding='utf8')
block = next(b for b in ninja.split('\nbuild ') if 'Animation.cpp.obj:' in b.split('\n')[0] and 'Cube.dir' in b.split('\n')[0])
options = [re.search('^  ' + name + ' = (.*)$', block, re.M)[1] for name in ('DEFINES', 'INCLUDES')]
out = args.output.resolve()
out.mkdir(parents=True, exist_ok=True)
(out/'poses.rsp').write_text('\n'.join(options), encoding='mbcs')
subprocess.run(['cl', '/nologo', '/std:c++17', '/EHsc', '/MD', '/O2', '/bigobj',
                '@poses.rsp', '/I' + str(root/'alpha/src/cube'), str(Path(__file__).with_name('poses.cpp').resolve())],
               cwd=out, check=True, creationflags=subprocess.BELOW_NORMAL_PRIORITY_CLASS)
with (out/'catalog.txt').open('wb') as catalog:
    subprocess.run([str(out/'poses.exe')], cwd=out, check=True, stdout=catalog,
                   creationflags=subprocess.BELOW_NORMAL_PRIORITY_CLASS)
