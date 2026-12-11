"""Exercise the Windows installer and deterministic archive writer with synthetic resources in scratch."""
import argparse
import json
import os
from pathlib import Path
import shutil
import subprocess
import tempfile

from release_living import OWNED, product, PLAYER_INDEX, sha256, tree, write_zip


def powershell(script, *args, success=True):
    result=subprocess.run(["powershell.exe","-NoProfile","-NonInteractive","-ExecutionPolicy","Bypass","-File",
                           str(script),*map(str,args)], text=True,capture_output=True)
    if (result.returncode==0)!=success:
        raise RuntimeError(f"{script.name} exited {result.returncode}\n{result.stdout}\n{result.stderr}")
    return result.stdout.strip()


def check(launcher, fingerprint_script, installer):
    with tempfile.TemporaryDirectory(prefix="nova-release-files-") as tmp:
        root=Path(tmp)
        old=root/"Owned with saves"
        payload=root/"Extracted release"
        (old/"Save").mkdir(parents=True)
        (old/"Save/characters.db").write_bytes(b"existing personal save")
        for name in OWNED:
            (old/name).write_bytes(("owned resource "+name).encode())
        before={n:sha256(p) for n,p in tree(old).items()}
        for name in ("NovaCube.exe","NovaServer.exe","nova-lua.dll","Launch Modded Cube World.cmd",
                     "Launch Modded Server.cmd","nova/engine-pack/pack.json"):
            path=payload/name
            path.parent.mkdir(parents=True,exist_ok=True)
            path.write_bytes(b"standalone installer fixture")
        recipe=payload/"nova/engine-pack/pack.json"
        recipe.write_text(json.dumps({"name":"Cube World Nova - Living World 2.2.123"}),encoding="utf-8")
        mod=payload/"mods/fixture/mod.json"
        mod.parent.mkdir(parents=True)
        mod.write_text('{"api":1,"id":"fixture","version":"1.0.0"}',encoding="ascii")
        (mod.parent/"main.lua").write_text("-- installer fixture\n",encoding="ascii")
        long_aware = (launcher.parent/"Cube World Mod Launcher.exe.config").is_file()
        deep_relative = "mods/fixture/models/nested/" + "z"*112 + "-coast-and-watch-opened-freight.cub"
        if long_aware:
            asset = payload / deep_relative
            asset.parent.mkdir(parents=True)
            asset.write_bytes(bytes.fromhex("01000000")*3 + bytes((92,118,144)))
        shutil.copyfile(launcher,payload/"Cube World Mod Launcher.exe")
        for name in OWNED:
            shutil.copyfile(old/name,payload/name)
        fingerprint=powershell(fingerprint_script,"-Installation",payload)
        for name in OWNED:
            (payload/name).unlink()
        (payload/"PACK-FINGERPRINT.txt").write_text(fingerprint+"\n",encoding="ascii")
        entries={n:sha256(p) for n,p in tree(payload).items()}
        (payload/PLAYER_INDEX).write_text(json.dumps(entries),encoding="utf-8")
        archive=root/(product(recipe)+"-Player-Server.zip")
        write_zip(archive,tree(payload))
        standalone=root/"Standalone"
        standalone.mkdir()
        standalone_script=standalone/installer.name
        shutil.copyfile(installer,standalone_script)
        shutil.copyfile(archive,standalone/archive.name)
        (standalone/"Living-World-2.2.99-Player-Server.zip").write_bytes(b"older package")
        powershell(standalone_script,"-Game",old)
        automatic=root/"Play Nova 2.2.123"
        assert sha256(automatic/"NovaCube.exe")==entries["NovaCube.exe"]
        powershell(standalone_script,"-Game",old,success=False)
        os.rename(standalone/archive.name,standalone/"Living-World-2.2.124-Player-Server.zip")
        powershell(standalone_script,"-Game",old,"-Destination",root/"Wrong label",success=False)
        assert not (root/"Wrong label").exists()
        author=root/"Author kit"
        (author/"distribution").mkdir(parents=True)
        (author/"recipe").mkdir()
        shutil.copyfile(recipe,author/"recipe/pack.json")
        shutil.copyfile(installer,author/installer.name)
        shutil.copyfile(archive,author/"distribution"/archive.name)
        (author/"Living-World-8.0.0-Player-Server.zip").write_bytes(b"unrelated")
        powershell(author/installer.name,"-Game",old,"-Destination",root/"Matched kit")
        assert sha256(root/"Matched kit/NovaCube.exe")==entries["NovaCube.exe"]
        os.utime(mod,(1600000000,1600000000))
        second=root/"roundtrip.zip"
        write_zip(second,tree(payload))
        assert sha256(archive)==sha256(second), "ZIP changed when only file timestamps changed"
        for i,source in enumerate((archive,payload)):
            target=root/f"Play side by side {i}"
            if i == 1 and long_aware:
                target = root/("the original long installation directory " * 2).strip()/"a second nested installation"/"Play side by side 1"
                assert len(str(target/deep_relative)) >= 260
            powershell(installer,"-Game",old,"-Distribution",source,"-Destination",target)
            assert not (target/"Save").exists()
            assert powershell(fingerprint_script,"-Installation",target)==fingerprint
            assert all(sha256(target/n)==h for n,h in entries.items())
            assert all(sha256(target/n)==before[n] and not (target/n).samefile(old/n) for n in OWNED)
            powershell(installer,"-Game",old,"-Distribution",source,"-Destination",target,success=False)
        (root/"Play side by side 0/data2.db").write_bytes(b"independent resource copy")
        assert sha256(target/"data2.db")==before["data2.db"]
        (payload/"NovaCube.exe").write_bytes(b"corrupted test payload")
        powershell(installer,"-Game",old,"-Distribution",payload,"-Destination",root/"Rejected",success=False)
        assert not (root/"Rejected").exists() and not list(root.glob(".nova-install-*"))
        assert before=={n:sha256(p) for n,p in tree(old).items()}
        print("ZIP and extracted installs agree with the launcher fingerprint; byte-stable archive, independent resource copies, existing destination, corrupt input, staging cleanup, and original save preservation passed.")


if __name__=="__main__":
    home=Path(__file__).resolve().parents[1]
    parser=argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--launcher",type=Path,required=True,help="A compiled Nova launcher to load as a library")
    parser.add_argument("--fingerprint-script",type=Path,default=home/"tests/installed_fingerprint.ps1")
    args=parser.parse_args()
    check(args.launcher.resolve(),args.fingerprint_script.resolve(),home/"Install-Living-World.ps1")
