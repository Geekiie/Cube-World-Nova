"""Exercise production world opening and SQLite writes against disposable databases."""
import argparse
from pathlib import Path

from check_fieldcraft_recipes import run


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--composed", type=Path, required=True)
    parser.add_argument("--alpha", type=Path, required=True)
    parser.add_argument("--sqlite-lib", type=Path, help="SQLite library from the production Ninja build")
    parser.add_argument("--server-build", type=Path, help="Exact x86 Ninja build directory")
    args = parser.parse_args()
    build = args.server_build or (args.sqlite_lib.parent if args.sqlite_lib else None)
    if not build:
        parser.error("supply the compiled server with --server-build or --sqlite-lib")
    run(args.composed.resolve(), build.resolve(), "legacy_layout", [args.alpha.resolve() / "thirdparty/sqlite"])
