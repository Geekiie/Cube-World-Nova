"""Stage listening test hosts at the same per-user Windows Firewall application path."""
import os
import shutil
import stat
from contextlib import contextmanager
from pathlib import Path


@contextmanager
def server_workspace():
    local_data = Path(os.environ["LOCALAPPDATA"]).absolute()
    parent = local_data / "CubeWorldNova" / "SDK"
    root = parent / "server-test"
    # A packaged Windows caller can see a virtualized LocalAppData through a
    # regular path. Keep this spelling for process creation and check identity
    # after creation. Reject symlinks and junctions in our part of the path.
    for part in (parent.parent, parent, root):
        if os.path.lexists(part) and part.lstat().st_file_attributes & stat.FILE_ATTRIBUTE_REPARSE_POINT:
            raise RuntimeError(f"Test server path contains a reparse point: {part}")
    root.parent.mkdir(parents=True, exist_ok=True)
    try:
        root.mkdir()
    except FileExistsError as error:
        raise RuntimeError(f"Test directory already exists: {root}. Allow an active test to finish, "
                           "or move the directory aside after an interrupted run.") from error
    created = root.stat(follow_symlinks=False)
    physical = root.resolve(strict=True)
    try:
        yield root
    finally:
        if root.resolve(strict=True) != physical or not os.path.samestat(created, root.stat(follow_symlinks=False)):
            raise RuntimeError(f"Test directory changed during the run: {root}")
        shutil.rmtree(root)
