"""Run the real Nova dedicated server, joining via the Alpha/Nova TCP protocol.

Import an original Alpha world, encounter its generated Warden, interrupt a live
windup, restart, and observe the same attack with a late second peer. Then import
a prior-schema fixture and verify the migrated record after another restart.
"""
import argparse
import contextlib
import hashlib
from pathlib import Path
import re
import shutil
import socket
import sqlite3
import struct
import subprocess
import threading
import time
import zlib

from alpha_world_fixture import FIXTURES, SEED, WORLD, stage_assets
from server_workspace import server_workspace

KEY = "nova/lantern-vale/encounter"
MOD = b"lantern-vale"
WIRE = 0x4e560003
PREFIX = struct.pack("<iH", WIRE, len(MOD))


def wait_for(callback, description, timeout=45):
    limit = time.monotonic() + timeout
    while time.monotonic() < limit:
        result = callback()
        if result:
            return result
        time.sleep(.025)
    raise TimeoutError(description)


def exact(sock, count):
    data = bytearray()
    while len(data) < count:
        block = sock.recv(count - len(data))
        if not block:
            raise EOFError("peer closed during admission")
        data.extend(block)
    return bytes(data)


class Peer:
    def __init__(self, fingerprint):
        self.socket = socket.create_connection(("127.0.0.1", 12345), timeout=5)
        self.messages = []
        try:
            self.socket.sendall(struct.pack("<ii", 17, 0x4e560001) + fingerprint.encode())
            reply, packet, self.id = struct.unpack("<iiq", exact(self.socket, 16))
            assert (reply, packet) == (16, 0), (reply, packet)
        except Exception:
            self.socket.close()
            raise
        self.socket.settimeout(None)
        self.reader = threading.Thread(target=self.drain, daemon=True)
        self.reader.start()

    def drain(self):
        data = bytearray()
        try:
            while block := self.socket.recv(65536):
                data.extend(block)
                while True:
                    start = data.find(PREFIX)
                    if start < 0:
                        del data[:max(0, len(data) - len(PREFIX) + 1)]
                        break
                    del data[:start]
                    if len(data) < 8 + len(MOD):
                        break
                    size, = struct.unpack_from("<H", data, 6)
                    if data[8:8+len(MOD)] != MOD or size > 8192:
                        del data[:1]
                        continue
                    end = 8 + len(MOD) + size
                    if len(data) < end:
                        break
                    self.messages.append(data[8+len(MOD):end].decode().split("|"))
                    del data[:end]
        except OSError:
            pass

    def close(self):
        with contextlib.suppress(OSError):
            self.socket.shutdown(socket.SHUT_RDWR)
        self.socket.close()
        self.reader.join(3)

    def move(self, x, y, z, hp=100):
        # Standard Alpha EntityData mask: position at bit 0 and health at bit 27.
        frame = struct.pack("<qQqqqf", self.id, 1 | 1 << 27,
                            round(x*65536), round(y*65536), round(z*65536), hp)
        data = zlib.compress(frame)
        self.socket.sendall(struct.pack("<ii", 0, len(data)) + data)

    def send(self, body):
        payload = body.encode()
        self.socket.sendall(struct.pack("<iHH", WIRE, len(MOD), len(payload)) + MOD + payload)

    def received(self, predicate, label):
        return wait_for(lambda: next((m for m in self.messages if predicate(m)), None), label)


class Host:
    def __init__(self, root, label):
        self.root = root
        self.log = root / (label + ".log")
        self.output = self.log.open("wb")
        self.process = subprocess.Popen([root / "Cube World Mod Launcher.exe", "--server"], cwd=root,
            stdin=subprocess.PIPE, stdout=self.output, stderr=self.output, creationflags=subprocess.CREATE_NO_WINDOW)
        self.peers = []

    def text(self):
        return self.log.read_text(errors="replace")

    def match(self, pattern, timeout=45):
        def poll():
            if self.process.poll() is not None:
                raise RuntimeError(self.text())
            return re.search(pattern, self.text())
        return wait_for(poll, pattern, timeout)

    def join(self):
        peer = Peer(self.match(r"Nova pack ([0-9a-f]{64})")[1])
        self.peers.append(peer)
        return peer

    def close(self):
        for peer in self.peers:
            peer.close()
        try:
            if self.process.poll() is None:
                self.process.communicate(b"q\n", timeout=45)
        except subprocess.TimeoutExpired:
            subprocess.run(["taskkill", "/PID", str(self.process.pid), "/T", "/F"], capture_output=True)
            self.process.wait()
            raise
        finally:
            self.output.close()
        if self.process.returncode != 0:
            raise RuntimeError(self.text())


@contextlib.contextmanager
def host(root, label):
    h = Host(root, label)
    try:
        h.match("Server started")
        yield h
    except Exception:
        print(h.text()[-12000:], flush=True)
        raise
    finally:
        h.close()


def blob(path, key):
    with contextlib.closing(sqlite3.connect(path)) as db:
        row = db.execute("SELECT value FROM blobs WHERE key=?", (key,)).fetchone()
        return row[0] if row else None


def check(game, package, fixture, report):
    original = hashlib.sha256(fixture.read_bytes()).hexdigest()
    assert len(blob(fixture, "time")) == 8 and blob(fixture, KEY) is None
    results = [f"Alpha fixture SHA-256 {original}; original clock {struct.unpack('<ii', blob(fixture, 'time'))}"]

    with server_workspace() as root:
        stage_assets(game, root)
        for file in package.iterdir():
            if file.is_file(): shutil.copy2(file, root / file.name)
        if (package/"mods/lantern-vale/mod.json").is_file():
            shutil.copytree(package/"mods", root/"mods")
        else:
            example = package / "nova" / "examples" / "lantern-vale"
            shutil.copytree(example, root / "mods" / "lantern-vale")
        (root / "Save").mkdir()
        db = root / "Save" / WORLD
        shutil.copy2(fixture, db)
        (root / "server.cfg").write_text(str(SEED))
        with host(root, "first") as h:
            h.match(r"VALE RESTORE world=server_341127 record=2\|idle\|0\|0\|0")
            peer = h.join()
            landmark = h.match(r"VALE LANDMARK x=(\d+) y=(\d+) z=(-?\d+)")
            x, y, z = map(int, landmark.groups())
            peer.move(x+1.5, y+.5, z+1)
            windup = peer.received(lambda m: m[:3] == ["S", "windup", "1"] and int(m[3]) >= 450,
                                   "peer saw generated Warden in first windup")
            results.append(f"Generated landmark {x},{y},{z}; Warden {windup[5]}; first windup {windup[3]} ms.")

        saved = blob(db, KEY).decode()
        version, phase, seq, elapsed, hits = saved.split("|")
        assert (version, phase, seq, hits) == ("2", "windup", "1", "0") and 0 < int(elapsed) < 2400, saved
        results.append("Stopped mid-attack with checkpoint " + saved)
        with host(root, "restart") as h:
            h.match("VALE RESTORE world=server_341127 record=" + re.escape(saved))
            one = h.join()
            h.match("VALE LANDMARK")
            one.move(x+1.5, y+.5, z+1)
            resumed = one.received(lambda m: m[:3] == ["S","windup","1"], "first peer resumed saved windup")
            assert int(resumed[3]) >= int(elapsed) and resumed[5] == windup[5]
            two = h.join()
            two.move(x+2.5, y+.5, z+1)
            two.send("sync")
            late = two.received(lambda m: m[:3] == ["S","windup","1"], "late joining peer received live windup")
            assert late[5] == resumed[5] and int(late[3]) >= int(resumed[3])
            # A client's authoritative-looking packet must not set phase, damage or health.
            two.send(f"H|1|1|0|{resumed[5]}")
            for observer in (one, two):
                for victim in (one, two):
                    hit = observer.received(lambda m: m[:3] == ["H","1",str(victim.id)],
                                            f"peer {observer.id} observed hit on {victim.id}")
                    assert float(hit[3]) == 88 and hit[4] == resumed[5], hit
                impact = observer.received(lambda m: m[:3] == ["S","impact","1"], "server-authoritative impact")
                assert impact[4] == "2", impact
            results.append(f"Restored Warden {resumed[5]} at {resumed[3]} ms; late join at {late[3]} ms. "
                           f"Both peers observed seq 1, two hits, and 100 -> 88 HP per target.")
        assert blob(db, KEY).decode().split("|")[-1] == "2"
        # The same world layout with a prior mod schema from the distributed fixture.
        shutil.copy2(fixture, db)
        v1 = (FIXTURES / "lantern-vale-v1.txt").read_text().strip().encode()
        with contextlib.closing(sqlite3.connect(db)) as connection:
            connection.execute("INSERT INTO blobs(key,value) VALUES(?,?)", (KEY,v1))
            connection.commit()
        with host(root, "migration") as h:
            h.match("VALE MIGRATION schema=1->2")
            h.match(r"VALE RESTORE world=server_341127 record=2\|windup\|11\|700\|0")
        migrated = blob(db, KEY)
        assert migrated == b"2|windup|11|700|0", migrated
        native_day, native_ms = struct.unpack("<ii", blob(fixture, "time"))
        saved_day, saved_ms = struct.unpack("<ii", blob(db, "time"))
        advanced_ms = (saved_day - native_day) * 86400000 + (saved_ms - native_ms)
        assert 0 <= advanced_ms < 3600000, (native_day, native_ms, saved_day, saved_ms)
        assert hashlib.sha256(fixture.read_bytes()).hexdigest() == original
        results.append(f"Migration {v1.decode()} -> {migrated.decode()}; existing Alpha clock "
                       f"{(native_day, native_ms)} -> {(saved_day, saved_ms)}.")
    if report:
        report.parent.mkdir(parents=True, exist_ok=True)
        report.write_text("\n".join(results) + "\n", encoding="utf-8")
    print("\n".join(results))


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("game", type=Path)
    parser.add_argument("--package", type=Path, default=Path(__file__).resolve().parents[2] / "package")
    parser.add_argument("--fixture", type=Path, default=FIXTURES / WORLD)
    parser.add_argument("--report", type=Path)
    args = parser.parse_args()
    check(args.game.resolve(), args.package.resolve(), args.fixture.resolve(), args.report)
