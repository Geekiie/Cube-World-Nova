"""Checks that overlapping edits report the affected file and both mod IDs."""
import sys
import tempfile
from pathlib import Path

sys.path.insert(0, str(Path(__file__).resolve().parents[1]))
from engine_pack import git_apply


def change(before, after):
    return (f"--- a/World.cpp\n+++ b/World.cpp\n@@ -1,3 +1,3 @@\n"
            f" // begin\n-{before}\n+{after}\n // end\n")


with tempfile.TemporaryDirectory(prefix="nova-conflict-") as work:
    root = Path(work)
    src = root / "source"
    src.mkdir()
    target = src / "World.cpp"
    target.write_bytes(b"// begin\nint rate = 10;\n// end\n")
    history = {}
    for name, before, after in [("long-days", 10, 5), ("winter-nights", 10, 3),
                                ("winter-nights", 5, 3)]:
        patch = root / (name + ".patch")
        patch.write_bytes(change(f"int rate = {before};", f"int rate = {after};").encode())
        try:
            git_apply(src, patch, name, history)
        except ValueError as e:
            if (name, before) != ("winter-nights", 10):
                raise
            assert all(text in str(e) for text in ["winter-nights", "long-days", "World.cpp"])
            print(e)
        else:
            assert (name, before) != ("winter-nights", 10)
    assert b"int rate = 3;" in target.read_bytes()
    print("PASS: ordered edits compose; incompatible edits identify both mods and the file.")
