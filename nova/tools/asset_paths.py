"""Choose the runtime asset owner in the workspace or the extracted author kit."""
from pathlib import Path


def runtime_path(owner):
    root = Path(__file__).resolve().parents[1]
    portable = root / "recipe/mods"
    if portable.is_dir():
        return portable / owner
    layer = "additions" if (root / "additions" / owner).is_dir() else "overrides"
    return root / layer / owner
