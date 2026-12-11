"""Apply the complete recipe to pristine files in a scratch directory. Starts no game or compiler."""
import argparse
import importlib.util
from pathlib import Path
import tempfile


def apply_recipe(pack, alpha, sdk, scratch):
    pack, alpha, sdk, scratch = (p.resolve() for p in (pack, alpha, sdk, scratch))
    if any(scratch.iterdir()):
        raise ValueError(f"Patch check requires an empty scratch directory: {scratch}")
    spec = importlib.util.spec_from_file_location("nova_recipe_verifier", sdk / "engine_pack.py")
    resolver = importlib.util.module_from_spec(spec)
    spec.loader.exec_module(resolver)
    _, mods, _ = resolver.read_pack(pack)
    patches = [("nova", sdk / "alpha-nova.patch")]
    for mod in mods:
        if mod["runtime"] and not mod["runtime"].is_relative_to(pack.parent):
            raise ValueError(f"Runtime escapes portable recipe: {mod['id']}")
        for patch in mod["patches"]:
            if not patch.is_relative_to(pack.parent):
                raise ValueError(f"Patch escapes portable recipe: {patch}")
            patches.append((mod["id"], patch))
    paths = set()
    for _, patch in patches:
        for line in patch.read_text(encoding="utf-8-sig").splitlines():
            if line.startswith(("+++ b/", "--- a/")):
                path = Path(line[6:].split("\\t")[0])
                if not (scratch / path).resolve().is_relative_to(scratch):
                    raise ValueError(f"Patch contains a path outside scratch: {path}")
                paths.add(path)
    for path in paths:
        source = sdk / "engine" / path.relative_to("nova-engine") if path.parts[0] == "nova-engine" else alpha / path
        if source.is_file():
            target = scratch / path
            target.parent.mkdir(parents=True, exist_ok=True)
            target.write_bytes(source.read_bytes().replace(b"\\r\\n", b"\\n"))
    owners = {}
    for mod_id, patch in patches:
        resolver.git_apply(scratch, patch, mod_id, owners)
    print(f"{len(mods)} mod entries resolved; {len(patches)} ordered patches applied across {len(paths)} paths")



if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--pack", type=Path, required=True)
    parser.add_argument("--alpha", type=Path, required=True)
    parser.add_argument("--sdk", type=Path, required=True)
    parser.add_argument("--scratch", type=Path, help="Optional new directory for inspecting composed source")
    args = parser.parse_args()
    if args.scratch:
        args.scratch.mkdir(parents=True, exist_ok=False)
        apply_recipe(args.pack, args.alpha, args.sdk, args.scratch)
    else:
        with tempfile.TemporaryDirectory() as scratch:
            apply_recipe(args.pack, args.alpha, args.sdk, Path(scratch))
