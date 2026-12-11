"""Run the released hosts against two loopback peers in a disposable Alpha installation."""
import argparse
import json
from pathlib import Path
import re
import shutil
import socket
import struct
import subprocess
import time
from contextlib import ExitStack
from server_workspace import server_workspace

p = argparse.ArgumentParser()
p.add_argument("game",type=Path)
p.add_argument("--package",type=Path,default=Path(__file__).resolve().parents[2]/"package")
args = p.parse_args()
with server_workspace() as root:
    for f in args.game.iterdir():
        if f.is_file() and f.suffix.lower() in {".dat",".db",".plx",".bmp",".dll"}: shutil.copy2(f,root/f.name)
    for f in args.package.iterdir():
        if f.is_file(): shutil.copy2(f,root/f.name)
    if (args.package/"mods").is_dir():
        shutil.copytree(args.package/"mods", root/"mods", dirs_exist_ok=True)
    mod = root/"mods"/"echo"
    mod.mkdir(parents=True)
    (mod/"mod.json").write_text(json.dumps(dict(id="echo",version="1.0",api=1)))
    (mod/"main.lua").write_text("""
nova.on("net.message", function(e)
    assert(nova.side == "server")
    assert(nova.send("echo-" .. e.payload, e.peer) == 1)
end)
""")
    launcher = root/"Cube World Mod Launcher.exe"
    def pack():
        out = subprocess.check_output([launcher,"--check"],text=True,stderr=subprocess.STDOUT)
        return re.search(r"Nova pack ([0-9a-f]{64})",out)[1].encode()
    expected = pack()
    (mod/"marker.txt").write_text("different asset")
    mismatch = pack()
    assert mismatch != expected
    (mod/"marker.txt").unlink()
    # A different real, valid host pair must be refused even if the mod files
    # are identical. A PE overlay changes the file identity without changing code.
    exe = root/"NovaCube.exe"
    original_size = exe.stat().st_size
    with exe.open("ab") as variant:
        variant.write(b"Nova compatibility test build")
    mismatch_engine = pack()
    with exe.open("r+b") as variant:
        variant.truncate(original_size)
    assert mismatch_engine not in {expected, mismatch} and pack() == expected
    with (root/"server-output.txt").open("w") as output:
        server = subprocess.Popen([launcher,"--server"],stdin=subprocess.PIPE,stdout=output,stderr=output)
        try:
            deadline = time.monotonic()+40
            while "Server started" not in (root/"server-output.txt").read_text(errors="replace"):
                if time.monotonic()>deadline or server.poll() is not None:
                    raise RuntimeError((root/"server-output.txt").read_text(errors="replace"))
                time.sleep(.1)
            with ExitStack() as sessions:
                def hello(fingerprint):
                    s = sessions.enter_context(socket.create_connection(("127.0.0.1",12345),timeout=10))
                    s.sendall(struct.pack("<ii",17,0x4e560001)+fingerprint)
                    f = sessions.enter_context(s.makefile("rb",buffering=0))
                    def read(n):
                        out=bytearray()
                        while len(out)<n:
                            part=f.read(n-len(out))
                            if not part: raise EOFError("peer closed")
                            out.extend(part)
                        return bytes(out)
                    reply=struct.unpack("<i",read(4))[0]
                    return s,read,reply
                for fingerprint in (mismatch, mismatch_engine):
                    rejected, _, reply = hello(fingerprint)
                    assert reply == 0x4e560002 and rejected.recv(1) == b""
                peers=[]
                for i in range(2):
                    s,read,reply=hello(expected)
                    assert reply==16
                    packet,peer=struct.unpack("<iq",read(12))
                    assert packet==0 and peer==i+1
                    peers.append(s)
                for index,s in enumerate(peers):
                    token=("nova-wire-test-%d"%index).encode()+b"\0binary"
                    s.sendall(struct.pack("<iHH",0x4e560003,4,len(token))+b"echo"+token)
                    reply=b"echo-"+token
                    marker=struct.pack("<iHH",0x4e560003,4,len(reply))+b"echo"+reply
                    data=b""
                    deadline=time.monotonic()+15
                    while marker not in data:
                        if time.monotonic()>deadline: raise TimeoutError("missing mod reply")
                        part=s.recv(65536)
                        if not part: raise EOFError("peer closed during echo")
                        data=data[-len(marker):]+part
            print("PASS: both hosts initialized. Changed mod asset and changed client executable each received the mismatch reply and closed before world admission. The next two matching peers received IDs 1 and 2 and their own binary replies.")
        finally:
            if server.poll() is None:
                server.stdin.write(b"q\n"); server.stdin.flush()
            try: result=server.wait(30)
            except subprocess.TimeoutExpired:
                subprocess.run(["taskkill","/PID",str(server.pid),"/T","/F"],capture_output=True)
                raise
            if result: raise RuntimeError((root/"server-output.txt").read_text(errors="replace"))
